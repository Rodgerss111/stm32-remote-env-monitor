typedef struct __attribute__((packed)) {
    uint32_t sector_magic;       // 0xAA55CC33
    uint32_t global_seq;         // Overall sector erase count
    uint16_t header_crc;         // Integrity of the header itself
} ext_sector_header_t;

typedef struct __attribute__((packed)) {
    uint8_t  data[29];
    uint16_t record_crc;         // CRC of data
    uint8_t  valid_marker;       // 0xAA (Written last)
} ext_telemetry_record_t;        // 32-byte aligned
