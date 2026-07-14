#include "fault_manager.h"
#include "supervisor_time.h"
#include <string.h>

static uint32_t current_fault_addr = FAULT_START_ADDR;

/* Re-using standardized CRC-16-CCITT utility */
extern uint16_t ComputeCRC16(const uint8_t* data, uint32_t len);

/**
 * @brief Hardened Recovery: Locates the write head by identifying the last valid
 * record and verifying the following slot for cleanliness.
 */
spi_flash_status_t Fault_Init(void) {
    bool found_valid = false;
    uint32_t last_valid_addr = 0;

    // 1. Scan the entire 512KB region for the LAST committed and valid record
    for (uint32_t addr = FAULT_START_ADDR; addr < FAULT_END_ADDR; addr += FAULT_RECORD_SIZE) {
        fault_record_t rec;
        if (SPI_Flash_Read(addr, (uint8_t*)&rec, FAULT_RECORD_SIZE) != SPI_FLASH_OK) {
            return SPI_FLASH_ERR_HAL;
        }

        if (rec.commit_marker == FAULT_COMMIT_MARKER) {
            if (ComputeCRC16((uint8_t*)&rec, 13) == rec.crc16) {
                last_valid_addr = addr;
                found_valid = true;
            }
        }
    }

    // 2. Bootstrap: No valid history found (Blank or Corrupt)
    if (!found_valid) {
        if (SPI_Flash_EraseSector(FAULT_START_ADDR) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        current_fault_addr = FAULT_START_ADDR;
        return SPI_FLASH_OK;
    }

    // 3. Evaluate the slot immediately following the last valid record
    uint32_t next_slot = last_valid_addr + FAULT_RECORD_SIZE;

    // Wrap check
    if (next_slot >= FAULT_END_ADDR) {
        if (SPI_Flash_EraseSector(FAULT_START_ADDR) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        current_fault_addr = FAULT_START_ADDR;
        return SPI_FLASH_OK;
    }

    // 4. Cleanliness Check: Ensure next slot is not dirty/torn
    uint8_t buffer[FAULT_RECORD_SIZE];
    if (SPI_Flash_Read(next_slot, buffer, FAULT_RECORD_SIZE) != SPI_FLASH_OK) {
        return SPI_FLASH_ERR_HAL;
    }

    bool is_clean = true;
    for (int i = 0; i < FAULT_RECORD_SIZE; i++) {
        if (buffer[i] != 0xFF) {
            is_clean = false;
            break;
        }
    }

    if (is_clean) {
        // Safe to resume writing here
        current_fault_addr = next_slot;
    } else {
        /* Next slot is dirty (torn write). Force rotation to the next physical sector 
         * to guarantee we land on erased silicon. */
        uint32_t current_sector = (next_slot / SPI_FLASH_SECTOR_SIZE) * SPI_FLASH_SECTOR_SIZE;
        uint32_t rotate_sector = current_sector + SPI_FLASH_SECTOR_SIZE;

        if (rotate_sector >= FAULT_END_ADDR) rotate_sector = FAULT_START_ADDR;

        if (SPI_Flash_EraseSector(rotate_sector) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        current_fault_addr = rotate_sector;
    }

    return SPI_FLASH_OK;
}

/**
 * @brief Logs system faults with 2-stage commit and sector-boundary erasure.
 */
spi_flash_status_t Fault_Log(fault_code_t code, uint16_t data) {
    // Sector-Aware Erasure: If we hit a boundary, wipe the sector
    if ((current_fault_addr % SPI_FLASH_SECTOR_SIZE) == 0) {
        if (SPI_Flash_EraseSector(current_fault_addr) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
    }

    fault_record_t rec = {
        .timestamp = Supervisor_GetUptime(),
        .code = (uint16_t)code,
        .data = data,
        .commit_marker = FAULT_COMMIT_MARKER
    };

    rec.crc16 = ComputeCRC16((uint8_t*)&rec, 13);

    // 2-Stage Write: Body (Marker=0xFF) then Commit Marker
    uint8_t actual_marker = rec.commit_marker;
    rec.commit_marker = 0xFF; 

    if (SPI_Flash_WritePage(current_fault_addr, (uint8_t*)&rec, FAULT_RECORD_SIZE - 1) != SPI_FLASH_OK) {
        return SPI_FLASH_ERR_HAL;
    }
    
    if (SPI_Flash_WritePage(current_fault_addr + FAULT_RECORD_SIZE - 1, &actual_marker, 1) != SPI_FLASH_OK) {
        return SPI_FLASH_ERR_HAL;
    }

    // Advance and wrap
    current_fault_addr += FAULT_RECORD_SIZE;
    if (current_fault_addr >= FAULT_END_ADDR) {
        current_fault_addr = FAULT_START_ADDR;
    }

    return SPI_FLASH_OK;
}