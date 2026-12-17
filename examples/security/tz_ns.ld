/* The non-secure image of the TrustZone example. It runs from the 16 MiB of plain RAM at 0x80000000 of the QEMU
   machine mps2-an505, which the IDAU of the model treats as non-secure and which has no memory protection
   controller to set up. The first 128 KiB hold the vector table and the code. The RAM starts with a block of 96
   bytes that the non-secure MPU makes read only. */
ENTRY(Reset_Handler)

MEMORY
{
    CODE (rx)   : ORIGIN = 0x80000000, LENGTH = 128K
    RAM   (rwx) : ORIGIN = 0x80020000, LENGTH = 64K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);
code_start = ORIGIN(CODE);
code_end = ORIGIN(CODE) + LENGTH(CODE);
ram_end = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > CODE
    .text       : { *(.text*) *(.rodata*) . = ALIGN(4); } > CODE

    .block (NOLOAD) : { block_start = .; . = . + 96; block_end = .; } > RAM
    .data : { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM
    _sidata = _sdata;
    .bss  : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
}
