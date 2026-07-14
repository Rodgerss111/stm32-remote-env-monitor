#include "ble_manager.h"
#include "flash_internal.h"
#include "nvm_record.h"
#include "image_header.h"

static uint32_t ota_write_ptr = 0;
static uint32_t ota_bytes_received = 0;

void OTA_Start(uint32_t target_slot_base) {
    ota_write_ptr = target_slot_base;
    ota_bytes_received = 0;
    // We do NOT erase the whole slot at once to prevent long blocking times
}

/**
 * @brief Processes a firmware chunk received over BLE.
 * Chunks are usually matched to BLE MTU (e.g., 244 bytes).
 */
void OTA_HandleDataChunk(uint8_t* data, uint16_t len) {
    // 1. Double-word align the data for STM32 Flash (8-byte chunks)
    // Note: In real impl, use a small SRAM buffer to collect 8-byte segments
    if (InternalFlash_WriteSRAM(ota_write_ptr, (uint64_t*)data, len / 8)) {
        ota_write_ptr += len;
        ota_bytes_received += len;
    } else {
        // Signal BLE_OTA_ERR to mobile app
    }
}

void OTA_Finalize(void) {
    nvm_record_t nvm;
    if (NVM_GetLatest(&nvm)) {
        // 1. Identify current inactive bank
        uint8_t next_slot = (nvm.confirmed_slot == 0) ? 1 : 0;
        
        // 2. Update NVM to signal the Bootloader to try the new bank
        nvm.pending_slot = next_slot;
        nvm.state = NVM_STATE_TRIAL;
        nvm.boot_attempts = 0;
        nvm.sequence_number++;
        
        // NVM_WriteRecord(next_metadata_addr, &nvm);
        
        // 3. System Reset to trigger Bootloader signature check
        HAL_NVIC_SystemReset();
    }
}