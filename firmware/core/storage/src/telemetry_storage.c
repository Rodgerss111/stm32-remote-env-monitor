#include "telemetry_storage.h"
#include <string.h>

static uint32_t current_write_addr = 0;
static uint32_t current_sequence = 0;

static uint16_t ComputeCRC16(const uint8_t* data, uint32_t len) {
    uint16_t crc = 0xFFFF;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x8000) crc = (crc << 1) ^ 0x1021;
            else crc <<= 1;
        }
    }
    return crc;
}

spi_flash_status_t Storage_Init(void) {
    uint32_t highest_seq = 0;
    uint32_t active_sector = STORAGE_TELEM_START_ADDR;
    bool found_valid_sector = false;

    // 1. Scan Sector Headers for Sequence Tracking
    for (uint32_t addr = STORAGE_TELEM_START_ADDR; addr < STORAGE_TELEM_END_ADDR; addr += SPI_FLASH_SECTOR_SIZE) {
        sector_header_t hdr;
        if (SPI_Flash_Read(addr, (uint8_t*)&hdr, sizeof(hdr)) != SPI_FLASH_OK) continue;

        if (hdr.magic == STORAGE_MAGIC_SECTOR) {
            if (ComputeCRC16((uint8_t*)&hdr, 8) == hdr.header_crc) {
                if (!found_valid_sector || (int32_t)(hdr.sequence - highest_seq) > 0) {
                    highest_seq = hdr.sequence;
                    active_sector = addr;
                    found_valid_sector = true;
                }
            }
        }
    }

    // 2. Bootstrap: If no valid sectors found, initialize Sector 0
    if (!found_valid_sector) {
        if (SPI_Flash_EraseSector(STORAGE_TELEM_START_ADDR) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        
        sector_header_t new_hdr = {
            .magic = STORAGE_MAGIC_SECTOR,
            .sequence = 1,
            .header_crc = 0
        };
        new_hdr.header_crc = ComputeCRC16((uint8_t*)&new_hdr, 8);
        
        if (SPI_Flash_WritePage(STORAGE_TELEM_START_ADDR, (uint8_t*)&new_hdr, sizeof(new_hdr)) != SPI_FLASH_OK) {
            return SPI_FLASH_ERR_HAL;
        }
        current_sequence = 1;
        current_write_addr = STORAGE_TELEM_START_ADDR + STORAGE_RECORD_SIZE;
        return SPI_FLASH_OK;
    }

    current_sequence = highest_seq;

    // 3. Find Write Frontier in active sector
    for (uint32_t addr = active_sector + STORAGE_RECORD_SIZE; addr < active_sector + SPI_FLASH_SECTOR_SIZE; addr += STORAGE_RECORD_SIZE) {
        uint8_t marker;
        if (SPI_Flash_Read(addr + STORAGE_RECORD_SIZE - 1, &marker, 1) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        
        if (marker == 0xFF) {
            uint8_t buffer[STORAGE_RECORD_SIZE];
            if (SPI_Flash_Read(addr, buffer, STORAGE_RECORD_SIZE) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
            
            bool is_clean = true;
            for(int i = 0; i < STORAGE_RECORD_SIZE; i++) {
                if(buffer[i] != 0xFF) { is_clean = false; break; }
            }
            
            if (is_clean) {
                current_write_addr = addr;
                return SPI_FLASH_OK;
            } else {
                break; // Dirty slot: Force rotation
            }
        }
    }

    current_write_addr = active_sector + SPI_FLASH_SECTOR_SIZE; 
    return SPI_FLASH_OK;
}

spi_flash_status_t Storage_LogRecord(telemetry_record_t* record) {
    if (record == NULL) return SPI_FLASH_ERR_HAL;

    if (current_write_addr + STORAGE_RECORD_SIZE > 
       ((current_write_addr / SPI_FLASH_SECTOR_SIZE + 1) * SPI_FLASH_SECTOR_SIZE) ||
       current_write_addr >= STORAGE_TELEM_END_ADDR) 
    {
        uint32_t next_sector = (current_write_addr / SPI_FLASH_SECTOR_SIZE) * SPI_FLASH_SECTOR_SIZE + SPI_FLASH_SECTOR_SIZE;
        if (next_sector >= STORAGE_TELEM_END_ADDR) next_sector = STORAGE_TELEM_START_ADDR;

        if (SPI_Flash_EraseSector(next_sector) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;

        sector_header_t hdr = {
            .magic = STORAGE_MAGIC_SECTOR,
            .sequence = current_sequence + 1,
            .header_crc = 0
        };
        hdr.header_crc = ComputeCRC16((uint8_t*)&hdr, 8);

        if (SPI_Flash_WritePage(next_sector, (uint8_t*)&hdr, sizeof(hdr)) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        
        current_sequence++; // Only update global state on success
        current_write_addr = next_sector + STORAGE_RECORD_SIZE;
    }

    record->crc16 = ComputeCRC16((uint8_t*)record, 30);
    uint8_t final_marker = STORAGE_COMMIT_MARKER;
    record->commit_marker = 0xFF; 

    // Step 1: Write record body
    if (SPI_Flash_WritePage(current_write_addr, (uint8_t*)record, STORAGE_RECORD_SIZE - 1) != SPI_FLASH_OK) {
        return SPI_FLASH_ERR_HAL;
    }

    // Step 2: Commit marker
    if (SPI_Flash_WritePage(current_write_addr + STORAGE_RECORD_SIZE - 1, &final_marker, 1) != SPI_FLASH_OK) {
        return SPI_FLASH_ERR_HAL;
    }

    current_write_addr += STORAGE_RECORD_SIZE;
    return SPI_FLASH_OK;
}
bool Storage_PeekNext(uint32_t read_addr, telemetry_record_t* out_record) {
    if (read_addr < STORAGE_TELEM_START_ADDR || read_addr >= STORAGE_TELEM_END_ADDR) return false;
    
    // Skip sector headers
    if ((read_addr % SPI_FLASH_SECTOR_SIZE) == 0) read_addr += STORAGE_RECORD_SIZE;

    telemetry_record_t temp;
    if (SPI_Flash_Read(read_addr, (uint8_t*)&temp, STORAGE_RECORD_SIZE) == SPI_FLASH_OK) {
        if (temp.commit_marker == STORAGE_COMMIT_MARKER) {
            if (ComputeCRC16((uint8_t*)&temp, 30) == temp.crc16) {
                *out_record = temp;
                return true;
            }
        }
    }
    return false;
}