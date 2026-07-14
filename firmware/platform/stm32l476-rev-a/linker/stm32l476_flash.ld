/* STM32L476RG Memory Map (1MB Flash, 128KB RAM) */
MEMORY
{
  BOOT (rx)      : ORIGIN = 0x08000000, LENGTH = 32K
  METADATA (rw)  : ORIGIN = 0x08008000, LENGTH = 8K    /* Redundant Ping-Pong NVM */
  APP_A (rx)     : ORIGIN = 0x0800A000, LENGTH = 480K  /* Current Slot */
  APP_B (rx)     : ORIGIN = 0x08082000, LENGTH = 480K  /* Update Slot */
  RAM (xrw)      : ORIGIN = 0x20000000, LENGTH = 96K   /* SRAM1 */
  SRAM2 (xrw)    : ORIGIN = 0x10000000, LENGTH = 32K   /* Retention RAM */
}

/* Define Symbols for the C Code to locate the update slots */
_app_a_start = ORIGIN(APP_A);
_app_b_start = ORIGIN(APP_B);
_metadata_start = ORIGIN(METADATA);