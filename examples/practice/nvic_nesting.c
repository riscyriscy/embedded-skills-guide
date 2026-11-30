/* Priorities and nesting on the NVIC. Interrupt 0 runs, and in its handler it makes
   interrupt 1 pending. The program runs three cases and prints the order of events.
   1. Interrupt 1 has the higher priority: it preempts interrupt 0 at once.
   2. The two have the same priority: interrupt 1 waits until interrupt 0 returns.
   3. Interrupt 1 has the higher priority, but interrupt 0 sets BASEPRI to that priority
      first: interrupt 1 waits until BASEPRI is lowered. */
#include <stdint.h>

#include "platform.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define NVIC_ISER0 REG(0xE000E100u)
#define NVIC_ISPR0 REG(0xE000E200u)
#define NVIC_IPR(n) (*(volatile uint8_t *)(0xE000E400u + (n)))

enum { LOW_IN = 'a', LOW_OUT = 'A', HIGH_IN = 'b', HIGH_OUT = 'B', MARK = '-' };

static volatile char log_text[16];
static volatile unsigned log_count;
static volatile uint32_t basepri_in_handler; /* 0: leave BASEPRI alone */

static void note(char event)
{
    log_text[log_count++] = event;
    log_text[log_count] = '\0';
}

void Irq0_Handler(void)
{
    note(LOW_IN);
    if (basepri_in_handler != 0u) {
        /* BASEPRI holds back every interrupt whose number is this or greater. */
        __asm__ volatile("msr basepri, %0" ::"r"(basepri_in_handler) : "memory");
    }
    NVIC_ISPR0 = 1u << 1; /* make interrupt 1 pending */
    __asm__ volatile("dsb\n\tisb" ::: "memory");
    note(MARK);
    if (basepri_in_handler != 0u) {
        /* now interrupt 1 can run */
        __asm__ volatile("msr basepri, %0" ::"r"(0) : "memory");
        __asm__ volatile("dsb\n\tisb" ::: "memory");
    }
    note(LOW_OUT);
}

void Irq1_Handler(void)
{
    note(HIGH_IN);
    note(HIGH_OUT);
}

static void run(const char *label, uint8_t prio0, uint8_t prio1, uint32_t basepri)
{
    log_count = 0;
    log_text[0] = '\0';
    basepri_in_handler = basepri;
    NVIC_IPR(0) = prio0;
    NVIC_IPR(1) = prio1;
    NVIC_ISER0 = 3u;
    NVIC_ISPR0 = 1u;
    __asm__ volatile("dsb\n\tisb" ::: "memory");
    while (log_count < 5u) {
    }
    plat_puts(label);
    plat_puts((const char *)log_text);
}

int main(void)
{
    plat_puts("a = interrupt 0 in, A = out, b = interrupt 1 in, B = out, - = after the pend");
    run("1. priorities 192 and 64", 192, 64, 0);
    run("2. priorities 128 and 128", 128, 128, 0);
    run("3. priorities 192 and 64, BASEPRI 64", 192, 64, 64);
    plat_exit(0);
}
