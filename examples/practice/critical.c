/* Two ways to protect data from interrupt handlers. Interrupt 0 has the priority 192 and
   interrupt 1 the priority 64, which is more urgent. In a critical section the program makes
   both pending and records an S. PRIMASK holds back both interrupts until the section ends.
   BASEPRI = 128 holds back interrupt 0 and lets interrupt 1 run inside the section. */
#include <stdint.h>

#include "platform.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define NVIC_ISER0 REG(0xE000E100u)
#define NVIC_ISPR0 REG(0xE000E200u)
#define NVIC_IPR(n) (*(volatile uint8_t *)(0xE000E400u + (n)))

static volatile char log_text[16];
static volatile unsigned log_count;

static void note(char event)
{
    log_text[log_count++] = event;
    log_text[log_count] = '\0';
}

void Irq0_Handler(void)
{
    note('a');
    note('A');
}

void Irq1_Handler(void)
{
    note('b');
    note('B');
}

static void barrier(void)
{
    __asm__ volatile("dsb\n\tisb" ::: "memory");
}

static void pend_both(void)
{
    NVIC_ISPR0 = 3u;
    barrier();
    note('S'); /* a statement inside the critical section */
}

static void report(const char *label)
{
    plat_puts(label);
    plat_puts((const char *)log_text);
    log_count = 0;
    log_text[0] = '\0';
}

int main(void)
{
    NVIC_IPR(0) = 192;
    NVIC_IPR(1) = 64;
    NVIC_ISER0 = 3u;

    __asm__ volatile("cpsid i" ::: "memory");
    pend_both();
    __asm__ volatile("cpsie i" ::: "memory");
    barrier();
    report("PRIMASK section:");

    __asm__ volatile("msr basepri, %0" ::"r"(128) : "memory");
    pend_both();
    __asm__ volatile("msr basepri, %0" ::"r"(0) : "memory");
    barrier();
    report("BASEPRI 128 section:");
    plat_exit(0);
}
