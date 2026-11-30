/* Moving the vector table to RAM. SysTick runs handler A from the table in flash. The program
   copies the table to RAM, points the SysTick entry at handler B, writes VTOR, and the next
   ticks run handler B. The RAM copy is aligned to 128 bytes, the smallest alignment that
   VTOR accepts for a table of 32 entries. */
#include <stdint.h>

#include "platform.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define SCB_VTOR REG(0xE000ED08u)
#define SYST_CSR REG(0xE000E010u)
#define SYST_RVR REG(0xE000E014u)
#define SYST_CVR REG(0xE000E018u)
#define SYSTICK_ENTRY 15u

static volatile uint32_t ticks_a;
static volatile uint32_t ticks_b;

static uint32_t ram_vectors[32] __attribute__((aligned(128)));

void SysTick_Handler(void)
{
    ticks_a++;
}

static void tick_b(void)
{
    ticks_b++;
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

int main(void)
{
    hex("VTOR at reset   ", SCB_VTOR);
    SYST_RVR = 0xFFFFu;
    SYST_CVR = 0;
    SYST_CSR = 7u; /* enable, interrupt, processor clock */
    while (ticks_a < 3u) {
    }

    const uint32_t *flash_vectors = (const uint32_t *)(uintptr_t)SCB_VTOR;
    for (unsigned i = 0; i < 16u; i++) {
        ram_vectors[i] = flash_vectors[i];
    }
    ram_vectors[SYSTICK_ENTRY] = (uint32_t)(uintptr_t)&tick_b; /* the address has bit 0 set */
    __asm__ volatile("dsb" ::: "memory");
    SCB_VTOR = (uint32_t)(uintptr_t)ram_vectors;
    __asm__ volatile("dsb\n\tisb" ::: "memory");
    hex("VTOR after copy ", SCB_VTOR);

    const uint32_t a_at_switch = ticks_a;
    while (ticks_b < 3u) {
    }
    SYST_CSR = 0;
    hex("handler A ticks ", ticks_a);
    hex("A at the switch ", a_at_switch);
    hex("handler B ticks ", ticks_b);
    plat_exit(ticks_a >= a_at_switch ? 0 : 1);
}
