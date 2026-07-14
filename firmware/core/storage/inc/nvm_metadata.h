#ifndef NVM_METADATA_H
#define NVM_METADATA_H

#include <stdint.h>

/* OTA States for recovery */
typedef enum {
    OTA_STATE_IDLE = 0x00,
    OTA_STATE_DOWNLOADING = 0x01,
    OTA_STATE_VERIFYING = 0x02,
    OTA_STATE_PENDING_COMMIT = 0x03,
    OTA_STATE_ROLLBACK = 0xFF
} ota_state_t;

/* Persistent Metadata Block - Must be 64-bit aligned for STM32 Flash writes */
typedef struct __attribute__((packed, aligned(8))) {
    uint32_t sequence_number;    // Monotonic counter for Ping-Pong logic
    uint8_t  active_bank;        // 0 = APP_A, 1 = APP_B
    uint8_t  boot_attempts;      // Counter to detect boot-loops post-update
    uint8_t  ota_state;          // From ota_state_t
    uint8_t  last_reset_reason;  // RCC_CSR register value or custom fault code
    uint8_t  reserved[20];       // Padding for alignment
    uint8_t  image_signature[64];// Ed25519 Signature
    uint16_t header_crc;         // CRC-16-CCITT of this structure
} nvm_boot_metadata_t;

#endif