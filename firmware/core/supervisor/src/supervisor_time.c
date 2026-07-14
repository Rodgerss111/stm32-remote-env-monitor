/* Use .noinit to ensure startup code (bss-zeroing) skips these variables */
__attribute__((section(".noinit"))) static uint32_t sram2_magic;
__attribute__((section(".noinit"))) static uint32_t sram2_magic_inv;
__attribute__((section(".noinit"))) static uint32_t telemetry_epoch_seconds;
__attribute__((section(".noinit"))) static uint32_t telemetry_epoch_seconds_inv;
void Supervisor_InitTime(void) {
    if (!(RTC->ISR & RTC_ISR_INITS)) return;

    RTC_TimeTypeDef sT; RTC_DateTypeDef sD;
    HAL_RTC_GetTime(&hrtc, &sT, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sD, RTC_FORMAT_BIN);
    uint32_t current_epoch = DateToEpoch(&sD, &sT);

    bool magic_valid = (sram2_magic == 0xFEEDFACE && sram2_magic_inv == ~0xFEEDFACE);
    bool epoch_valid = (telemetry_epoch_seconds == ~telemetry_epoch_seconds_inv);

    if (!magic_valid || !epoch_valid) {
        telemetry_epoch_seconds = current_epoch;
        telemetry_epoch_seconds_inv = ~current_epoch;
        sram2_magic = 0xFEEDFACE;
        sram2_magic_inv = ~0xFEEDFACE;
    }
}