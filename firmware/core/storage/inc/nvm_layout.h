#include <stdint.h>

typedef struct __attribute__((packed, aligned(8))) {
    // Header & Versioning (12 bytes)
    uint32_t magic;              // 0x534D5254
    uint32_t sequence_number;    // Monotonic
    uint32_t struct_version;     
    
    // Image Info (12 bytes)
    uint32_t app_version;        
    uint32_t anti_rollback_cnt;  
    uint32_t image_size_bytes;
    
    // Integrity (96 bytes)
    uint8_t  image_digest[32];   // SHA-256
    uint8_t  image_signature[64];// Ed25519
    
    // State (4 bytes)
    uint8_t  active_slot;        // 0=A, 1=B
    uint8_t  boot_attempts;      
    uint8_t  confirmation_state; 
    uint8_t  reserved[5];        // Padded to 126 bytes
    
    // Checksum (2 bytes)
    uint16_t header_crc;         // CRC-16-CCITT over first 126 bytes
} nvm_record_t;