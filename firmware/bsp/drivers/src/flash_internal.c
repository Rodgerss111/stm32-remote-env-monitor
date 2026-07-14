#include "stm32l476xx.h"
#include <stdbool.h>

#define NVM_BASE_ADDR   0x08010000
#define NVM_LIMIT_ADDR  0x08013FFF
#define NVM_MAX_DWORDS  ((NVM_LIMIT_ADDR - NVM_BASE_ADDR + 1) / 8)

/* Named target-header flags per RM0351 */
#define FLASH_L4_ERRS (FLASH_SR_OPERR   | FLASH_SR_PROGERR | FLASH_SR_WRPERR | \
                       FLASH_SR_PGAERR  | FLASH_SR_PGSERR  | FLASH_SR_SIZERR | \
                       FLASH_SR_PEMPTY  | FLASH_SR_RDERR   | FLASH_SR_FASTERR| \
                       FLASH_SR_MISERR)

__attribute__((section(".RamFunc"), noinline))
bool InternalFlash_WriteNVM(uint32_t address, const uint64_t* data, uint32_t dw_count) {
    if (data == NULL || dw_count == 0 || dw_count > NVM_MAX_DWORDS) return false;
    if ((uintptr_t)data % 8 != 0 || address % 8 != 0) return false;
    if (address < NVM_BASE_ADDR || address > NVM_LIMIT_ADDR) return false;
    
    uint32_t write_bytes = dw_count * 8;
    if (write_bytes > (NVM_LIMIT_ADDR + 1 - address)) return false;

    uintptr_t data_start = (uintptr_t)data;
    uintptr_t data_end = data_start + (uintptr_t)write_bytes;
    if (data_end < data_start) return false; 

    bool in_sram1 = (data_start >= SRAM1_BASE && data_end <= (SRAM1_BASE + 96*1024));
    bool in_sram2 = (data_start >= SRAM2_BASE && data_end <= (SRAM2_BASE + 32*1024));
    if (!in_sram1 && !in_sram2) return false;

    for (uint32_t i = 0; i < dw_count; i++) {
        if (((volatile uint64_t*)address)[i] != 0xFFFFFFFFFFFFFFFF) return false;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (FLASH->CR & FLASH_CR_LOCK) {
        FLASH->KEYR = 0x45670123U; FLASH->KEYR = 0xCDEF89ABU;
    }

    bool success = true;
    for (uint32_t i = 0; i < dw_count; i++) {
        uint32_t timeout = 1000000;
        while ((FLASH->SR & FLASH_SR_BSY) && --timeout);
        if (timeout == 0) { success = false; break; }

        FLASH->SR = FLASH_L4_ERRS; // Explicit write-one-to-clear
        FLASH->CR |= FLASH_CR_PG;

        ((volatile uint32_t*)address)[0] = (uint32_t)data[i];
        ((volatile uint32_t*)address)[1] = (uint32_t)(data[i] >> 32);

        timeout = 1000000;
        while ((FLASH->SR & FLASH_SR_BSY) && --timeout);

        if (timeout == 0 || (FLASH->SR & FLASH_L4_ERRS)) { success = false; break; }
        if (*(volatile uint64_t*)address != data[i]) { success = false; break; }
        address += 8;
    }

    FLASH->CR &= ~FLASH_CR_PG;
    FLASH->CR |= FLASH_CR_LOCK;
    __set_PRIMASK(primask);
    return success;
}