#ifndef TELEMETRY_STORAGE_H
#define TELEMETRY_STORAGE_H

#include <stdint.h>
#include <stdbool.h>
#include "spi_flash.h"

#define STORAGE_TELEM_START_ADDR    0x00000000
#define STORAGE_TELEM_END_ADDR      0x00700000 
#define STORAGE_RECORD_SIZE         32         
#define STORAGE_MAGIC_SECTOR        0x544C4D31 
#define STORAGE_COMMIT_MARKER       0xAA

typedef struct __attribute__((packed)) {
    uint32_t timestamp;
    int16_t  temperature;    // scaled * 100
    uint16_t humidity;       // scaled * 100
    uint16_t air_quality;    
    uint8_t  reserved[19];   
    uint16_t crc16;          // CRC-16-CCITT of bytes 0-29
    uint8_t  commit_marker;  // STORAGE_COMMIT_MARKER
} telemetry_record_t;

_Static_assert(sizeof(telemetry_record_t) == STORAGE_RECORD_SIZE, "Alignment Mismatch");

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t sequence;
    uint16_t header_crc;
    uint8_t  reserved[22];   // Pad to exactly 32 bytes for perfect page alignment
} sector_header_t;

_Static_assert(sizeof(sector_header_t) == STORAGE_RECORD_SIZE, "Header must match record size");

spi_flash_status_t Storage_Init(void);
spi_flash_status_t Storage_LogRecord(telemetry_record_t* record);
bool Storage_GetNextForSync(uint32_t* read_ptr, telemetry_record_t* out_record);

#endif