MEMORY
{
  FLASH (rx) : ORIGIN = 0x08014000, LENGTH = 432K
  RAM (xrw)   : ORIGIN = 0x20000000, LENGTH = 96K
}

SECTIONS
{
  /* SRAM2 is reserved for cross-reset persistence */
  .sram2_persistent (NOLOAD) :
  {
    . = ALIGN(8);
    *(.sram2_data)
    *(.sram2_data*)
    . = ALIGN(8);
  } > SRAM2

  /* Functions executing from RAM to allow Bank 1 Flash programming */
  .RamFunc :
  {
    . = ALIGN(8);
    _sram_func_start = .;
    *(.RamFunc)
    *(.RamFunc*)
    . = ALIGN(8);
    _sram_func_end = .;
  } > RAM AT > FLASH
  
  _sram_func_load = LOADADDR(.RamFunc);
  .noinit (NOLOAD) :
    {
        . = ALIGN(8);
        _s_noinit = .;
        *(.noinit)
        *(.noinit*)
        . = ALIGN(8);
        _e_noinit = .;
    } > SRAM2
}
