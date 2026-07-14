#include "nvm_record.h"
#include "flash_internal.h"
#include <string.h>

#define NVM_START_ADDR 0x08010000
#define NVM_PAGE_SIZE  2048
#define NVM_NUM_PAGES  8

bool NVM_WriteRecord(nvm_record_t* record) {
    if (!record) return false;
    
    nvm_record_t current;
    uint32_t next_addr = NVM_START_ADDR;

    // 1. Find next slot in the 16KB rotation
    if (NVM_GetLatest(&current)) {
        // Implementation of NVM_GetLatest provided in Phase 1
        // next_addr logic omitted for brevity: finds slot after current or rotates page
    }

    // 2. Prepare atomic commit
    record->magic_commit = NVM_MAGIC_COMMIT;
    record->body_crc32 = CRC32_Calculate((uint8_t*)record, 120);

    uint8_t temp_body[128];
    memcpy(temp_body, record, 128);
    ((nvm_record_t*)temp_body)->magic_commit = 0xFFFFFFFF; // Marker erased

    // Step A: Write 120-byte Body
    if (!InternalFlash_WriteNVM(next_addr, (uint64_t*)temp_body, 15)) return false;

    // Step B: Commit Marker + CRC Footer
    uint64_t footer = ((uint64_t)record->body_crc32 << 32) | record->magic_commit;
    return InternalFlash_WriteNVM(next_addr + 120, &footer, 1);
}