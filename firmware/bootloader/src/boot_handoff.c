/**
 * @file boot_handoff.c
 * @brief Final Stage Bootloader Handoff.
 * 
 * INTERFACE GUARANTEE: This function MUST ONLY be called after the image at 
 * slot_base has been cryptographically authenticated (Signature + SHA256) 
 * and verified against the anti-rollback counter.
 */
void Boot_JumpToApp(uint32_t slot_base) {
    const image_header_t* header = (const image_header_t*)slot_base;
    uint32_t vtor_addr = slot_base + 512;
    uint32_t msp_val = *(volatile uint32_t*)vtor_addr;
    uint32_t reset_handler = *(volatile uint32_t*)(vtor_addr + 4);

    /* 1. Strict MSP Validation: Reject one-past-end and enforce 8-byte alignment */
    if (msp_val < SRAM1_BASE || msp_val >= (SRAM1_BASE + 96*1024) || (msp_val % 8) != 0) {
        return;
    }
    
    if (header->image_size > (432*1024 - 512)) return;
    
    uint32_t entry_point = reset_handler & ~1u;
    if (entry_point < vtor_addr || entry_point >= (vtor_addr + header->image_size)) return;
    if (!(reset_handler & 1u)) return;

    __disable_irq();
    SysTick->CTRL = 0;
    SysTick->VAL = 0;
    /* Clear pending system exceptions */
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

    for (uint8_t i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFF; 
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    HAL_RCC_DeInit();
    SCB->VTOR = vtor_addr;
    __set_MSP(msp_val);
    __DSB(); __ISB();

    ((void (*)(void))reset_handler)();
}