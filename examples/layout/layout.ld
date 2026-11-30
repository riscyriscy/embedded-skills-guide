/* A linker script with the sections that link.ld of the project leaves out. Flash holds
   the vector table, the code and the read-only data. RAM starts with a guard, then the
   stack of the program, then the stack of the interrupt handlers, then .data and .bss.
   FAST is a second, small RAM: the role of the CCM of an STM32F4 or the DTCM of a
   Cortex-M7. */
ENTRY(Reset_Handler)

STACK_SIZE  = 1K;  /* the program, on the process stack */
MSTACK_SIZE = 512; /* interrupt handlers, on the main stack */
GUARD_SIZE  = 32;

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 16K
    FAST  (rwx) : ORIGIN = 0x01000000, LENGTH = 64K
}

SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
    .text       : { *(.text*) . = ALIGN(4); } > FLASH
    .rodata     : { *(.rodata*) . = ALIGN(4); } > FLASH

    /* The guard is the lowest 32 bytes of RAM. The MPU marks it as no access, so a
       stack that grows down past its limit ends in a fault. */
    .guard (NOLOAD) : { _sguard = .; . += GUARD_SIZE; _eguard = .; } > RAM
    .stack (NOLOAD) : {
        . = ALIGN(8); _stack_limit = .; . += STACK_SIZE; _stack_top = .;
    } > RAM
    .mstack (NOLOAD) : { . = ALIGN(8); . += MSTACK_SIZE; _estack = .; } > RAM

    _sidata = LOADADDR(.data);
    .data : { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss  : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM

    _sifast = LOADADDR(.fast);
    .fast : { _sfast = .; *(.fast*) . = ALIGN(4); _efast = .; } > FAST AT > FLASH

    ASSERT(_sguard == ORIGIN(RAM), "the guard must be the lowest address of RAM")
    ASSERT((_sguard & 31) == 0, "the guard must be aligned to its size")
}
