_ram_size = 16k;

MEMORY
{
    FLASH (rx) : ORIGIN = 0x8000000, LENGTH = 4K
    FLASH_CONFIG (r) : ORIGIN = 0x8007800, LENGTH = 2K
    RAM (xrw) : ORIGIN = 0x20000000, LENGTH = _ram_size
}

INCLUDE linker.ld
