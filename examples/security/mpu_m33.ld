/* A linker script for mpu_m33.c: the machine mps2-an505 in the secure state, with the flash at the secure
   address 0x10000000 and the RAM (32 KiB) at 0x30000000. The first 96 bytes of the RAM are the block that the MPU
   makes read only. */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x10000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x30000000, LENGTH = 32K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);
flash_start = ORIGIN(FLASH);
flash_end = ORIGIN(FLASH) + LENGTH(FLASH);
ram_end = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .block (NOLOAD) : { block_start = .; . = . + 96; block_end = .; } > RAM
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
    .text       : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH

    _sidata = LOADADDR(.data);
    .data : { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss  : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
}
