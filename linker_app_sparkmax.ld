_ram_size = 40k;

MEMORY
{
    FLASH (rx) : ORIGIN = 0x8001000, LENGTH = 250K
    FLASH_CONFIG (r) : ORIGIN = 0x803F800, LENGTH = 2K
    RAM (xrw) : ORIGIN = 0x20000000, LENGTH = _ram_size
}

INCLUDE linker.ld
