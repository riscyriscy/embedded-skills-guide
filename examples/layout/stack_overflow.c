/* A recursive function that uses 56 bytes of stack for each call, and two layouts.
   GUARD=0: the project layout with a 2 KiB RAM. The stack is at the top of RAM and grows
   down into .data and .bss, which hold the variable "victim". Nothing stops it.
   GUARD=1: layout.ld. The program runs on the process stack, which has a guard below it
   that the MPU marks as no access. The handlers run on the main stack. The overflow ends
   in the MemManage handler. */
#include <stdint.h>

#include "platform.h"

#ifndef GUARD
#define GUARD 1
#endif
#ifndef LEVELS
#define LEVELS 24u /* 24 calls use 24 * 56 = 1344 bytes */
#endif

#define REG(address) (*(volatile uint32_t *)(address))
#define SCB_SHCSR REG(0xE000ED24u)
#define SCB_CFSR  REG(0xE000ED28u)
#define SCB_MMFAR REG(0xE000ED34u)
#define MPU_CTRL  REG(0xE000ED94u)
#define MPU_RNR   REG(0xE000ED98u)
#define MPU_RBAR  REG(0xE000ED9Cu)
#define MPU_RASR  REG(0xE000EDA0u)

extern uint32_t _sguard, _stack_limit, _stack_top;

/* 1 KiB of initialized data, which the linker places at the start of RAM, and the variable
   that the overflow reaches first, in .bss above it. */
volatile uint32_t spacer[256] = {1};
volatile uint32_t victim;
volatile uint32_t depth_reached;

static void hex(const char *label, uint32_t value)
{
    static char line[40]; /* not on the stack: QEMU reads it for the host */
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

__attribute__((noinline)) static uint32_t recurse(uint32_t levels)
{
    volatile uint32_t pad[12];
    for (unsigned i = 0; i < 12u; i++) {
        pad[i] = 0xAAAA0000u | levels;
    }
    depth_reached = levels;
    if (levels == 0u) {
        return pad[0];
    }
    return recurse(levels - 1u) + (pad[11] & 1u);
}

#if GUARD
void MemManage_Handler(void)
{
    uint32_t psp;
    __asm__ volatile("mrs %0, psp" : "=r"(psp));
    plat_puts("MemManage fault");
    hex("  CFSR  ", SCB_CFSR); /* bit 1: data access, bit 7: MMFAR is valid */
    hex("  MMFAR ", SCB_MMFAR);
    hex("  PSP   ", psp);
    hex("  stack limit ", (uint32_t)(uintptr_t)&_stack_limit);
    hex("  levels left ", depth_reached);
    plat_exit(4);
}

static void guard_and_switch(void)
{
    MPU_RNR = 0;
    MPU_RBAR = (uint32_t)(uintptr_t)&_sguard;
    /* 2^5 = 32 bytes, no access, no execute, region on */
    MPU_RASR = (4u << 1) | 1u | (1u << 28);
    SCB_SHCSR |= 1u << 16; /* enable MemManage, or it is a HardFault */
    MPU_CTRL = 1u | 4u;    /* enable, default map for the rest */
    uint32_t top = (uint32_t)(uintptr_t)&_stack_top;
    /* CONTROL.SPSEL = 2: thread mode uses the process stack */
    __asm__ volatile("msr psp, %0\n\t"
                     "mov r0, #2\n\t"
                     "msr control, r0\n\t"
                     "isb"
                     :
                     : "r"(top)
                     : "r0", "memory");
}
#endif

int main(void)
{
#if GUARD
    guard_and_switch();
    plat_puts("guard on, program on the process stack");
#endif
    if (spacer[0] != 1u) { /* the initialized data is read, so the linker keeps it */
        plat_exit(2);
    }
    victim = 0x600DF00Du;
    hex("victim at     ", (uint32_t)(uintptr_t)&victim);
    (void)recurse(LEVELS);
    hex("victim after  ", victim);
    plat_puts(victim == 0x600DF00Du ? "no damage" : "victim was overwritten, and the program did not notice");
    plat_exit(victim == 0x600DF00Du ? 0 : 1);
}
