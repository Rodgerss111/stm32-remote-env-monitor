#ifndef NVM_RECORD_H
#define NVM_RECORD_H

#include <stdint.h>
#include <stdbool.h>

#define NVM_MAGIC         0x534D5254
#define NVM_COMMIT_MARKER 0xA5

typedef enum {
    NVM_STATE_IDLE = 0,
    NVM_STATE_UPDATING,
    NVM_STATE_TRIAL,
    NVM_STATE_RECOVERY
} nvm_app_state_t;

typedef struct __attribute__((packed, aligned(8))) {
    uint32_t magic;              // NVM_MAGIC
    uint32_t sequence_number;
    uint32_t struct_version;
    uint32_t app_version;
    uint32_t anti_rollback_cnt;
    uint32_t image_size_bytes;
    uint8_t  image_digest[32];   // SHA-256
    uint8_t  image_signature[64];// Ed25519
    uint8_t  confirmed_slot;     // 0=A, 1=B
    uint8_t  pending_slot;       // 0=A, 1=B (Target for trial)
    uint8_t  boot_attempts;      // Reset to 0 on confirmation
    uint8_t  state;              // nvm_app_state_t
    uint8_t  reserved[1];
    uint8_t  commit_marker;      // NVM_COMMIT_MARKER
    uint16_t header_crc;         // CRC-16-CCITT over first 126 bytes
} nvm_record_t;

_Static_assert(sizeof(nvm_record_t) == 128, "NVM record alignment error");

#endif