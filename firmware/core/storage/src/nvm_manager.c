#include "nvm_record.h"

#define NVM_START_ADDR 0x08010000
#define NVM_PAGE_SIZE  2048
#define NVM_NUM_PAGES  8

/**
 * @brief Finds the most recent valid metadata record in the 16KB NVM region.
 */
nvm_record_t NVM_GetLatest(void) {
    nvm_record_t latest = {0};
    uint32_t highest_seq = 0;

    for (int i = 0; i < NVM_NUM_PAGES; i++) {
        uint32_t page_addr = NVM_START_ADDR + (i * NVM_PAGE_SIZE);
        
        // Scan each of the 16 record slots in the page
        for (int slot = 0; slot < 16; slot++) {
            nvm_record_t* rec = (nvm_record_t*)(page_addr + (slot * 128));
            
            if (rec->magic == 0x534D5254 && CRC_Verify(rec)) {
                // Serial Number Arithmetic: (new - old) > 0 handles wrap
                if ((int32_t)(rec->sequence_number - highest_seq) > 0) {
                    highest_seq = rec->sequence_number;
                    latest = *rec;
                }
            }
        }
    }
    return latest;
}