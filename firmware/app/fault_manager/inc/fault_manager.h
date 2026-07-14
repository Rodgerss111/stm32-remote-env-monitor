#ifndef FAULT_MANAGER_H
#define FAULT_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "spi_flash.h"

#define FAULT_START_ADDR    0x00700000
#define FAULT_END_ADDR      0x00780000
#define FAULT_RECORD_SIZE   16
#define FAULT_COMMIT_MARKER 0xAA

typedef enum {
    FAULT_NONE = 0,
    FAULT_WATCHDOG_RESET,
    FAULT_BROWNOUT_EVENT,
    FAULT_SENSOR_COMM_ERR,
    FAULT_STORAGE_ERR,
    FAULT_OTA_SIG_FAIL,
    FAULT_RTC_CORRUPT
} fault_code_t;

typedef struct __attribute__((packed)) {
    uint32_t timestamp;
    uint16_t code;          // fault_code_t
    uint16_t data;          // Supplemental error info
    uint8_t  reserved[5];   
    uint16_t crc16;         // CRC-16-CCITT of bytes 0-12
    uint8_t  commit_marker; // Written last: FAULT_COMMIT_MARKER
} fault_record_t;

_Static_assert(sizeof(fault_record_t) == FAULT_RECORD_SIZE, "Alignment Mismatch");

spi_flash_status_t Fault_Init(void);
spi_flash_status_t Fault_Log(fault_code_t code, uint16_t data);
bool Fault_GetNext(uint32_t* read_ptr, fault_record_t* out_record);

#endif