#include "stm32l4xx_hal.h"
#include "app_config.h"
#include "error_codes.h"
#include "power_manager.h"
#include "supervisor_time.h"
#include "telemetry_storage.h"
#include "fault_manager.h"
#include "scheduler.h"
#include "ble_manager.h"

/* Linker symbols for SRAM-resident flash driver */
extern uint32_t _sram_func_load;
extern uint32_t _sram_func_start;
extern uint32_t _sram_func_end;

/**
 * @brief Copies Flash-writing routines to SRAM to prevent Bank 1 execution stalls.
 */
static void System_InitRamFunc(void) {
    uint32_t *src = &_sram_func_load;
    uint32_t *dst = &_sram_func_start;
    uint32_t len = (uint32_t)(&_sram_func_end - &_sram_func_start);
    while (len--) {
        *dst++ = *src++;
    }
}

void System_Init(void) {
    HAL_Init();
    SystemClock_Config(); 
    
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_SPI1_Init();
    MX_ADC1_Init();
    MX_RTC_Init();
    
    Power_Init();
    System_InitRamFunc(); // Critical: Copy code BEFORE any NVM/OTA write
    
    Supervisor_Init();    // Resets task heartbeats for first cycle
    Supervisor_InitTime();
    
    if (Storage_Init() != SPI_FLASH_OK) {
        /* Fatal Hardware Fault: Halt system to prevent data corruption */
        Fault_Log(FAULT_STORAGE_ERR, 0);
        while (1) {
            HAL_PWREx_EnterSTOP2Mode(PWR_STOPENTRY_WFI); // Low-power park
        }
    }
    Fault_Init();
    
    BLE_Init();
    BLE_StartAdvertising(BLE_COMMISSIONING_WINDOW);

    MX_IWDG_Init();
    HAL_IWDG_Refresh(&hiwdg); // Early pet to prevent reset during BLE window
}

int main(void) {
    System_Init();
    Scheduler_Run(); 
    return 0;
}