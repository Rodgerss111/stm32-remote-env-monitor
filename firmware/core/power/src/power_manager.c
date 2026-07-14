#include "power_manager.h"
#include "stm32l4xx_hal.h"
#include "fault_manager.h"

extern ADC_HandleTypeDef hadc1;
extern RTC_HandleTypeDef hrtc;

void Power_Init(void) {
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = SENSOR_RAIL_PIN | RADIO_RAIL_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    Power_SetSensorRail(false);
    Power_SetRadioRail(false);

    /* ADC Calibration: Required once after reset for L4 series */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
}

void Power_SetSensorRail(bool enable) {
    HAL_GPIO_WritePin(SENSOR_RAIL_GPIO_PORT, SENSOR_RAIL_PIN, 
                     enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Power_SetRadioRail(bool enable) {
    HAL_GPIO_WritePin(RADIO_RAIL_GPIO_PORT, RADIO_RAIL_PIN, 
                     enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief Transitions to Stop 2. MSI is used as wakeup clock to speed up restoration.
 */
void Power_EnterStop2(uint32_t timeout_sec) {
    if (timeout_sec == 0) return;

    HAL_SuspendTick();

    /* Ensure RTC is configured for 1Hz ck_spre (Prescalers: Asynch=127, Synch=255 for 32.768kHz) */
    HAL_RTCEx_DeactivateWakeUpTimer(&hrtc);
    HAL_RTCEx_SetWakeUpTimer_IT(&hrtc, timeout_sec, RTC_WAKEUPCLOCK_CK_SPRE_16BITS);

    /* Enter Stop 2: Preserves SRAM, IO states, and Low Power Regulators */
    HAL_PWREx_EnterSTOP2Mode(PWR_STOPENTRY_WFI);

    /* --- WAKEUP --- */
    
    /* Restore Clock: Stop 2 resets system clock to MSI. 
       We must re-enable the high-speed source (HSE/PLL) for SPI/I2C stability. */
    extern void SystemClock_Config(void);
    SystemClock_Config(); 
    
    HAL_ResumeTick();
}

/**
 * @brief RTC Wakeup Callback - Essential to clear flags and prevent immediate re-wake.
 */
void HAL_RTCEx_WakeUpTimerEventCallback(RTC_HandleTypeDef *hrtc) {
    /* Flag is cleared by HAL internally; this serves as the sync point for the scheduler */
    __NOP(); 
}

uint16_t Power_GetVoltageMV(void) {
    /* VREFINT Calibration value address for STM32L476 */
    const uint16_t* VREFINT_CAL_ADDR = (uint16_t*)0x1FFF75AA; 
    
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_VREFINT;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5; // High sampling time for VREFINT stability
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
        uint32_t val = HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
        if (val == 0) return 0;
        
        /* VDD = 3.0V * VREFINT_CAL / VREFINT_DATA */
        return (uint16_t)((3000 * (*VREFINT_CAL_ADDR)) / val);
    }
    HAL_ADC_Stop(&hadc1);
    return 0;
}