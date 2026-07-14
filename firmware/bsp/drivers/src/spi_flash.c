#include "spi_flash.h"
#include "stm32l4xx_hal.h"
#include "cmsis_compiler.h"

extern SPI_HandleTypeDef hspi1;

/**
 * HARDWARE/SOFTWARE INTERFACE CONTRACT:
 * 1. SPI BUS ARBITRATION: This driver uses an atomic 'g_flash_locked' flag. 
 *    All other SPI1 clients must use the same atomic locking mechanism.
 * 2. INTERRUPT SAFETY: The lock/unlock sequence is interrupt-safe. However, 
 *    the SPI operations use HAL_Delay(); SysTick must be running.
 * 3. SPI CLOCK: Read timeouts assume SPI Clock >= 1MHz.
 * 4. WP# PIN: Must be Open-Drain or Wired-OR with external supervisors.
 */

#define FLASH_CS_GPIO_PORT  GPIOA
#define FLASH_CS_PIN        GPIO_PIN_4
#define FLASH_WP_GPIO_PORT  GPIOB
#define FLASH_WP_PIN        GPIO_PIN_2

#define CMD_WREN            0x06
#define CMD_RDSR1           0x05
#define CMD_PAGE_PROG       0x02
#define CMD_SECTOR_ERASE    0x20
#define CMD_READ_DATA       0x03
#define CMD_JEDEC_ID        0x9F

#define SR1_BUSY_MASK       0x01
#define SR1_WEL_MASK        0x02

static volatile bool g_flash_locked = false;

static void CS_Low(void)  { HAL_GPIO_WritePin(FLASH_CS_GPIO_PORT, FLASH_CS_PIN, GPIO_PIN_RESET); }
static void CS_High(void) { HAL_GPIO_WritePin(FLASH_CS_GPIO_PORT, FLASH_CS_PIN, GPIO_PIN_SET); }
static void WP_Unlock(void) { HAL_GPIO_WritePin(FLASH_WP_GPIO_PORT, FLASH_WP_PIN, GPIO_PIN_SET); }
static void WP_Lock(void)   { HAL_GPIO_WritePin(FLASH_WP_GPIO_PORT, FLASH_WP_PIN, GPIO_PIN_RESET); }

/**
 * @brief Atomic Lock Entry. Prevents race conditions in pre-emptive environments.
 */
static bool Try_Lock(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (g_flash_locked) {
        __set_PRIMASK(primask);
        return false;
    }
    g_flash_locked = true;
    __set_PRIMASK(primask);
    return true;
}

static void Unlock(void) {
    g_flash_locked = false;
}

static spi_flash_status_t Get_Status(uint8_t* status) {
    uint8_t cmd = CMD_RDSR1;
    CS_Low();
    HAL_StatusTypeDef tx = HAL_SPI_Transmit(&hspi1, &cmd, 1, SPI_FLASH_TIMEOUT_HAL_MS);
    HAL_StatusTypeDef rx = HAL_SPI_Receive(&hspi1, status, 1, SPI_FLASH_TIMEOUT_HAL_MS);
    CS_High();
    return (tx == HAL_OK && rx == HAL_OK) ? SPI_FLASH_OK : SPI_FLASH_ERR_HAL;
}

static spi_flash_status_t Wait_Busy_And_Verify(uint32_t timeout_ms) {
    uint32_t tickstart = HAL_GetTick();
    uint8_t status;
    
    while ((HAL_GetTick() - tickstart) < timeout_ms) {
        if (Get_Status(&status) != SPI_FLASH_OK) return SPI_FLASH_ERR_HAL;
        if (!(status & SR1_BUSY_MASK)) {
            /* If BUSY=0 but WEL=1, the command was ignored (abort) */
            return (status & SR1_WEL_MASK) ? SPI_FLASH_ERR_ABORTED : SPI_FLASH_OK;
        }
        HAL_Delay(1); 
    }
    return SPI_FLASH_ERR_TIMEOUT;
}

static spi_flash_status_t Verify_WEL(void) {
    uint8_t status;
    spi_flash_status_t ret = Get_Status(&status);
    if (ret != SPI_FLASH_OK) return ret;
    return (status & SR1_WEL_MASK) ? SPI_FLASH_OK : SPI_FLASH_ERR_WRITE_PROT;
}

spi_flash_status_t SPI_Flash_Init(void) {
    if (!Try_Lock()) return SPI_FLASH_ERR_BUSY;

    uint8_t cmd = CMD_JEDEC_ID;
    uint8_t id[3] = {0};
    
    WP_Lock();
    CS_Low();
    HAL_StatusTypeDef tx = HAL_SPI_Transmit(&hspi1, &cmd, 1, SPI_FLASH_TIMEOUT_ID_MS);
    HAL_StatusTypeDef rx = HAL_SPI_Receive(&hspi1, id, 3, SPI_FLASH_TIMEOUT_ID_MS);
    CS_High();

    Unlock();
    if (tx != HAL_OK || rx != HAL_OK) return SPI_FLASH_ERR_HAL;
    if (id[0] != 0xEF || id[2] != 0x17) return SPI_FLASH_ERR_ID;
    
    return SPI_FLASH_OK;
}

spi_flash_status_t SPI_Flash_EraseSector(uint32_t addr) {
    if (addr + SPI_FLASH_SECTOR_SIZE > SPI_FLASH_TOTAL_SIZE) return SPI_FLASH_ERR_BOUNDS;
    if (Power_GetVoltageMV() < 2850) return SPI_FLASH_ERR_VOLTAGE;
    if (!Try_Lock()) return SPI_FLASH_ERR_BUSY;

    WP_Unlock();
    uint8_t wren = CMD_WREN;
    CS_Low();
    HAL_StatusTypeDef h_ret = HAL_SPI_Transmit(&hspi1, &wren, 1, SPI_FLASH_TIMEOUT_HAL_MS);
    CS_High();
    
    spi_flash_status_t res = (h_ret == HAL_OK) ? Verify_WEL() : SPI_FLASH_ERR_HAL;
    if (res == SPI_FLASH_OK) {
        uint8_t cmd[4] = {CMD_SECTOR_ERASE, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF};
        CS_Low();
        h_ret = HAL_SPI_Transmit(&hspi1, cmd, 4, SPI_FLASH_TIMEOUT_HAL_MS);
        CS_High();

        if (h_ret != HAL_OK) res = SPI_FLASH_ERR_HAL;
        else res = Wait_Busy_And_Verify(SPI_FLASH_TIMEOUT_ERASE_MS);
    }

    WP_Lock();
    Unlock();
    return res;
}

spi_flash_status_t SPI_Flash_WritePage(uint32_t addr, const uint8_t* data, uint16_t len) {
    if (addr + len > SPI_FLASH_TOTAL_SIZE || len > SPI_FLASH_PAGE_SIZE) return SPI_FLASH_ERR_BOUNDS;
    if (Power_GetVoltageMV() < 2850) return SPI_FLASH_ERR_VOLTAGE;
    if (!Try_Lock()) return SPI_FLASH_ERR_BUSY;

    WP_Unlock();
    uint8_t wren = CMD_WREN;
    CS_Low();
    HAL_StatusTypeDef h_ret = HAL_SPI_Transmit(&hspi1, &wren, 1, SPI_FLASH_TIMEOUT_HAL_MS);
    CS_High();

    spi_flash_status_t res = (h_ret == HAL_OK) ? Verify_WEL() : SPI_FLASH_ERR_HAL;
    if (res == SPI_FLASH_OK) {
        uint8_t cmd[4] = {CMD_PAGE_PROG, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF};
        CS_Low();
        h_ret = HAL_SPI_Transmit(&hspi1, cmd, 4, SPI_FLASH_TIMEOUT_HAL_MS);
        if (h_ret == HAL_OK) {
            h_ret = HAL_SPI_Transmit(&hspi1, (uint8_t*)(uintptr_t)data, len, SPI_FLASH_TIMEOUT_PROG_MS);
        }
        CS_High();

        if (h_ret != HAL_OK) res = SPI_FLASH_ERR_HAL;
        else res = Wait_Busy_And_Verify(SPI_FLASH_TIMEOUT_PROG_MS);
    }

    WP_Lock();
    Unlock();
    return res;
}

spi_flash_status_t SPI_Flash_Read(uint32_t addr, uint8_t* buf, uint32_t len) {
    if (addr + len > SPI_FLASH_TOTAL_SIZE) return SPI_FLASH_ERR_BOUNDS;
    if (!Try_Lock()) return SPI_FLASH_ERR_BUSY;
    
    /* Assumes SPI Clock >= 1MHz for formula validity */
    uint32_t timeout = 100 + (len / 100); 
    uint8_t cmd[4] = {CMD_READ_DATA, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF};
    
    CS_Low();
    HAL_StatusTypeDef tx = HAL_SPI_Transmit(&hspi1, cmd, 4, SPI_FLASH_TIMEOUT_HAL_MS);
    HAL_StatusTypeDef rx = (tx == HAL_OK) ? HAL_SPI_Receive(&hspi1, buf, len, timeout) : tx;
    CS_High();
    
    Unlock();
    return (rx == HAL_OK) ? SPI_FLASH_OK : SPI_FLASH_ERR_HAL;
}