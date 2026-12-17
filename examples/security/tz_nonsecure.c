/* The non-secure image of the TrustZone example. It sets up the non-secure MPU, calls the secure gateway function
   secure_sign three times, and then does one forbidden thing. TEST=1 writes to a block that the non-secure MPU
   makes read only, and the MemManage fault is handled here, in the non-secure state. TEST=2 reads secure RAM
   directly, and the SecureFault is handled in the secure state, because the non-secure code cannot catch it. */
#include <stddef.h>
#include <stdint.h>

#include "platform.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define SCB_SHCSR REG(0xE000ED24u)
#define SCB_CFSR  REG(0xE000ED28u)
#define SCB_MMFAR REG(0xE000ED34u)
#define MPU_TYPE  REG(0xE000ED90u)
#define MPU_CTRL  REG(0xE000ED94u)
#define MPU_RNR   REG(0xE000ED98u)
#define MPU_RBAR  REG(0xE000ED9Cu)
#define MPU_RLAR  REG(0xE000EDA0u)
#define MPU_MAIR0 REG(0xE000EDC0u)

#define RBAR_AP_RW (1u << 1)
#define RBAR_AP_RO (3u << 1)
#define RBAR_XN    (1u << 0)
#define RLAR_ATTR(i) ((uint32_t)(i) << 1)
#define RLAR_ENABLE 1u

#ifndef TEST
#define TEST 1
#endif

extern uint8_t block_start[], block_end[], ram_end[], code_start[], code_end[];

int secure_sign(const uint8_t *message, size_t length, uint8_t *tag);

static uint8_t message[5] = {'h', 'e', 'l', 'l', 'o'};
static uint8_t tag[16];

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

static void region(unsigned number, const void *first, const void *last, uint32_t rbar_bits)
{
    MPU_RNR = number;
    MPU_RBAR = ((uint32_t)(uintptr_t)first & ~0x1Fu) | rbar_bits;
    MPU_RLAR = ((uint32_t)(uintptr_t)last & ~0x1Fu) | RLAR_ATTR(0) | RLAR_ENABLE;
}

void MemManage_Handler(void)
{
    plat_puts("MemManage fault, handled in the non-secure state");
    hex("  CFSR  ", SCB_CFSR);
    if ((SCB_CFSR & 0x80u) != 0u) {
        hex("  MMFAR ", SCB_MMFAR);
    }
    hex("  block is at ", (uint32_t)(uintptr_t)block_start);
    plat_exit(4);
}

static void sign(const char *what, uint8_t *where)
{
    int result = secure_sign(message, sizeof message, where);
    plat_puts(what);
    hex("  result ", (uint32_t)result);
    if (result == 0) {
        hex("  tag[0..3] ", ((uint32_t)where[0] << 24) | ((uint32_t)where[1] << 16) |
                              ((uint32_t)where[2] << 8) | where[3]);
    }
}

int main(void)
{
    plat_puts("non-secure: start");
    hex("non-secure MPU regions: ", (MPU_TYPE >> 8) & 0xFFu);
    MPU_MAIR0 = 0xFFu;
    region(0, code_start, code_end - 1, RBAR_AP_RO);
    region(1, block_start, block_end - 1, RBAR_AP_RO | RBAR_XN);
    region(2, block_end, ram_end - 1, RBAR_AP_RW | RBAR_XN);
    SCB_SHCSR |= 1u << 16;
    MPU_CTRL = 1u | 4u;
    __asm__ volatile("dsb\n isb" ::: "memory");
    plat_puts("non-secure MPU on");

    sign("secure_sign with a tag buffer in non-secure RAM", tag);
    sign("secure_sign with a tag buffer in secure RAM", (uint8_t *)0x30000000u);
    sign("secure_sign with a tag buffer in the read only block", block_start);

#if TEST == 1
    plat_puts("write to the read only block");
    block_start[3] = 1u;
#else
    plat_puts("read secure RAM directly");
    hex("  value ", REG(0x30000000u));
#endif
    plat_puts("not reached");
    plat_exit(0);
}
