#include "uptime.h"

/* 
 * Returns monotonic seconds since first boot.
 * RTC persists through Stop 2 and uses LSE (32.768kHz).
 */
uint32_t Uptime_GetSeconds(void) {
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate; 
    // Date must be read to unlock the shadow registers
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
    
    // Convert current RTC time/date to epoch or relative seconds
    return (uint32_t)compute_relative_seconds(&sTime, &sDate);
}