#ifndef SPI_FLASH_H
#define SPI_FLASH_H

#include <stdint.h>
#include <stdbool.h>

#define SPI_FLASH_SECTOR_SIZE       4096
#define SPI_FLASH_PAGE_SIZE         256
#define SPI_FLASH_TOTAL_SIZE        (8 * 1024 * 1024)

/* Timeouts (W25Q64JV Max Specs) */
#define SPI_FLASH_TIMEOUT_ERASE_MS  500
#define SPI_FLASH_TIMEOUT_PROG_MS   10
#define SPI_FLASH_TIMEOUT_HAL_MS    5
#define SPI_FLASH_TIMEOUT_ID_MS     10

typedef enum {
    SPI_FLASH_OK = 0,
    SPI_FLASH_ERR_VOLTAGE,      // VDD below 2.85V
    SPI_FLASH_ERR_TIMEOUT,      // Flash internal busy timeout
    SPI_FLASH_ERR_ID,           // JEDEC ID mismatch
    SPI_FLASH_ERR_HAL,          // STM32 SPI peripheral error
    SPI_FLASH_ERR_BOUNDS,       // Address/Length out of range
    SPI_FLASH_ERR_WRITE_PROT,   // WEL bit failed to set
    SPI_FLASH_ERR_ABORTED,      // Internal abort (BP-bits/Protection)
    SPI_FLASH_ERR_BUSY          // Driver/Bus locked by another task
} spi_flash_status_t;

spi_flash_status_t SPI_Flash_Init(void);
spi_flash_status_t SPI_Flash_EraseSector(uint32_t addr);
spi_flash_status_t SPI_Flash_WritePage(uint32_t addr, const uint8_t* data, uint16_t len);
spi_flash_status_t SPI_Flash_Read(uint32_t addr, uint8_t* buf, uint32_t len);

#endif