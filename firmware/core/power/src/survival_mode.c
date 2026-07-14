#include "power_manager.h"
#include "fault_manager.h"
#include "spi_flash.h"
#include "stm32l4xx_hal.h"

/**
 * @brief Parks the system in ultra-low power.
 * NOTE: For IWDG to stop in Shutdown, the IWDG_STDBY and IWDG_STOP bits 
 * must be set in the FLASH_OPTR register (Option Bytes).
 */
void Supervisor_EnterSafeState(void) {
    Fault_Log(FAULT_BROWNOUT_EVENT, Power_GetVoltageMV());

    /* 1. Wait for External Flash to finish pending ops */
    uint32_t timeout = 1000; // 1 second safety cap
    uint8_t status = 0;
    while (timeout--) {
        // Read Status Register 1, check BUSY bit (0x01)
        if (SPI_Flash_ReadStatus(&status) == SPI_FLASH_OK && !(status & 0x01)) {
            break;
        }
        HAL_Delay(1);
    }

    /* 2. De-energize rails */
    Power_SetSensorRail(false);
    Power_SetRadioRail(false);

    /* 3. Enter Shutdown Mode (Lowest power, SRAM cleared) */
    HAL_PWREx_EnterSHUTDOWNMode();
    
    /* System stops here until battery replacement or reset */
}