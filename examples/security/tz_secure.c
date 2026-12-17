/* The secure image of the TrustZone example on the QEMU machine mps2-an505. It makes the veneer area callable
   from the non-secure state (the IDAU of the SSE-200 needs NSCCFG for that, and the SAU names the area), tells
   the security attribution unit that the 16 MiB of plain RAM at 0x80000000 is non-secure, turns on the
   SecureFault, points the non-secure state at its vector table and enters it. The secure gateway function
   secure_sign is in secure_entry.c. SecureFault_Handler reports a non-secure access to secure memory and ends
   the run. */
#include <arm_cmse.h>
#include <stdint.h>

#include "platform.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define SCB_SHCSR REG(0xE000ED24u)
#define SAU_CTRL  REG(0xE000EDD0u)
#define SAU_RNR   REG(0xE000EDD8u)
#define SAU_RBAR  REG(0xE000EDDCu)
#define SAU_RLAR  REG(0xE000EDE0u)
#define SAU_SFSR  REG(0xE000EDE4u)
#define SAU_SFAR  REG(0xE000EDE8u)
#define VTOR_NS   REG(0xE002ED08u)
#define SECCTL_NSCCFG REG(0x50080014u) /* bit 0: the IDAU lets the code alias 0x10000000 be non-secure callable */

#define SAU_ENABLE 1u
#define SAU_NSC    2u

#define NS_BASE   0x80000000u
#define VENEERS   0x1003F000u
#define VENEERS_END 0x1003FFFFu

typedef void (*ns_function)(void) __attribute__((cmse_nonsecure_call));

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

static void sau_region(unsigned number, uint32_t first, uint32_t last, uint32_t flags)
{
    SAU_RNR = number;
    SAU_RBAR = first & ~0x1Fu;
    SAU_RLAR = (last & ~0x1Fu) | flags | SAU_ENABLE;
}

void SecureFault_Handler(void)
{
    plat_puts("SecureFault, handled in the secure state");
    hex("  SFSR  ", SAU_SFSR); /* bit 3: attribution unit violation, bit 6: SFAR valid */
    if ((SAU_SFSR & 0x40u) != 0u) {
        hex("  SFAR  ", SAU_SFAR);
    }
    plat_exit(5);
}

int main(void)
{
    plat_puts("secure: start");
    SECCTL_NSCCFG |= 1u;
    sau_region(0, VENEERS, VENEERS_END, SAU_NSC); /* the veneers: non-secure callable */
    sau_region(1, NS_BASE, NS_BASE + 0x00FFFFFFu, 0u); /* plain RAM: non-secure */
    SAU_CTRL = 1u; /* enable the unit; what no region names is secure */
    SCB_SHCSR |= 1u << 19; /* enable the SecureFault, or it is a HardFault */
    __asm__ volatile("dsb\n isb" ::: "memory");

    const uint32_t *ns_vectors = (const uint32_t *)NS_BASE;
    VTOR_NS = NS_BASE;
    __asm__ volatile("msr msp_ns, %0" ::"r"(ns_vectors[0]));
    ns_function ns_reset = (ns_function)cmse_nsfptr_create(ns_vectors[1]);
    plat_puts("secure: entering the non-secure state");
    ns_reset();
    plat_puts("secure: the non-secure state returned");
    plat_exit(0);
}
