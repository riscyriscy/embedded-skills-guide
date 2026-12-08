/* The memory protection unit of the Cortex-M33 (Armv8-M), in the secure state of the QEMU machine
   mps2-an505. A region is a base address and an inclusive limit, both multiples of 32 bytes, so the read
   only block here has 96 bytes, which the Cortex-M4 unit of mpu_demo.c cannot describe. Regions must not
   overlap, so the RAM is split around the block. Region 0 is the flash, read only and executable. Region 1
   is the block, read only. Region 2 is the rest of the RAM, read and write, never executable.
   TEST=1 writes to the block, TEST=2 jumps to code in RAM. Both end in the MemManage handler. */
#include <stdint.h>

#include "platform.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define SCB_SHCSR  REG(0xE000ED24u)
#define SCB_CFSR   REG(0xE000ED28u)
#define SCB_MMFAR  REG(0xE000ED34u)
#define MPU_TYPE   REG(0xE000ED90u)
#define MPU_CTRL   REG(0xE000ED94u)
#define MPU_RNR    REG(0xE000ED98u)
#define MPU_RBAR   REG(0xE000ED9Cu)
#define MPU_RLAR   REG(0xE000EDA0u)
#define MPU_MAIR0  REG(0xE000EDC0u)

#define RBAR_AP_RW  (1u << 1) /* read and write, any privilege */
#define RBAR_AP_RO  (3u << 1) /* read only, any privilege */
#define RBAR_XN     (1u << 0) /* no instruction fetch */
#define RLAR_ATTR(i) ((uint32_t)(i) << 1)
#define RLAR_ENABLE 1u

#ifndef TEST
#define TEST 1
#endif

/* The linker script places the block at the start of the RAM and gives it 96 bytes. */
extern uint8_t block_start[], block_end[], ram_end[];
extern uint8_t flash_start[], flash_end[];
static uint16_t ram_code[2] __attribute__((aligned(8), unused)) = {
    0x4770, 0xBF00}; /* bx lr, nop */

static void region(unsigned number, const void *first, const void *last,
                   uint32_t rbar_bits, unsigned attribute)
{
    MPU_RNR = number;
    MPU_RBAR = ((uint32_t)(uintptr_t)first & ~0x1Fu) | rbar_bits;
    MPU_RLAR = ((uint32_t)(uintptr_t)last & ~0x1Fu) | RLAR_ATTR(attribute) | RLAR_ENABLE;
}

static void hex(const char *label, uint32_t value)
{
    char line[40];
    unsigned n = 0;
    while (*label != '\0') {
        line[n++] = *label++;
    }
    line[n++] = '0';
    line[n++] = 'x';
    for (int shift = 28; shift >= 0; shift -= 4) {
        line[n++] = "0123456789abcdef"[(value >> shift) & 0xFu];
    }
    line[n] = '\0';
    plat_puts(line);
}

void MemManage_Handler(void)
{
    plat_puts("MemManage fault");
    hex("  CFSR  ", SCB_CFSR); /* bit 0: instruction, bit 1: data, bit 7: MMFAR valid */
    if ((SCB_CFSR & 0x80u) != 0u) {
        hex("  MMFAR ", SCB_MMFAR);
    }
    hex("  block is at ", (uint32_t)(uintptr_t)block_start);
    plat_exit(4);
}

int main(void)
{
    hex("MPU regions: ", (MPU_TYPE >> 8) & 0xFFu);
    /* The attribute index selects a byte of MAIR0: 0xFF is normal memory, write back. */
    MPU_MAIR0 = 0xFFu;
    region(0, flash_start, flash_end - 1, RBAR_AP_RO, 0);
    region(1, block_start, block_end - 1, RBAR_AP_RO | RBAR_XN, 0);
    region(2, block_end, ram_end - 1, RBAR_AP_RW | RBAR_XN, 0);
    SCB_SHCSR |= 1u << 16; /* enable the MemManage fault, or it is a HardFault */
    MPU_CTRL = 1u | 4u;    /* enable, keep the default map for privileged code */
    __asm__ volatile("dsb\n isb" ::: "memory");
    plat_puts("MPU on");

#if TEST == 1
    plat_puts("write to the read only block");
    block_start[3] = 1u;
#else
    plat_puts("call code in RAM");
    ((void (*)(void))((uintptr_t)ram_code | 1u))();
#endif
    plat_puts("not reached");
    plat_exit(0);
}
