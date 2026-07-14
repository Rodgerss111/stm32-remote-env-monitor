#include "telemetry_storage.h"
#include "comms_interface.h"

#define MAX_RECORDS_PER_PACKET 3
static uint32_t last_synced_addr = 0; // Should be persisted in NVM Metadata

void Telemetry_SyncTask(void) {
    if (!Comms_IsReady()) return;

    uint8_t batch_buffer[MAX_RECORDS_PER_PACKET * STORAGE_RECORD_SIZE];
    uint8_t count = 0;
    uint32_t temp_addr = last_synced_addr;

    // 1. Peek & Batch
    for (int i = 0; i < MAX_RECORDS_PER_PACKET; i++) {
        telemetry_record_t rec;
        if (Storage_PeekNext(temp_addr, &rec)) {
            memcpy(&batch_buffer[count * STORAGE_RECORD_SIZE], &rec, STORAGE_RECORD_SIZE);
            count++;
            temp_addr += STORAGE_RECORD_SIZE;
        } else {
            break; 
        }
    }

    // 2. Send Batch
    if (count > 0) {
        if (Comms_SendTelemetry(batch_buffer, count * STORAGE_RECORD_SIZE) == COMMS_OK) {
            // Update the sync address only after successful handoff to the stack
            // Note: For 100% reliability, move this to the OnTxData callback.
            last_synced_addr = temp_addr;
        }
    }
}