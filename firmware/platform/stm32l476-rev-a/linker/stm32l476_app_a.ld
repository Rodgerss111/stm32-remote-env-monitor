MEMORY
{
  FLASH (rx) : ORIGIN = 0x08014000, LENGTH = 432K
  RAM (xrw)   : ORIGIN = 0x20000000, LENGTH = 96K
}

/* Strict Bank 1 Boundary Check */
ASSERT(ORIGIN(FLASH) + LENGTH(FLASH) <= 0x08080000, "Slot A overlaps into Bank 2")