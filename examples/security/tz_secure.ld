/* The secure image of the TrustZone example on the QEMU machine mps2-an505: code at the secure address
   0x10000000 and RAM (32 KiB) at 0x30000000. The last 4 KiB of the code region hold the secure gateway
   veneers, which the link command places there with --section-start=.gnu.sgstubs=0x1003F000. */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x10000000, LENGTH = 252K
    RAM   (rwx) : ORIGIN = 0x30000000, LENGTH = 32K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
    .text       : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH

    _sidata = LOADADDR(.data);
    .data : { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss  : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
}
