/* A program that logs through the RTT style channel of rtt_lite.c. It writes four lines, stops at
   rtt_checkpoint where the host reads them, writes twenty more lines while nobody reads, and stops again. The
   host is the script rtt_read.py in gdb, which does what a debug probe does with a real RTT channel. */
#include <stdint.h>

#include "platform.h"
#include "rtt_lite.h"

static size_t number(char *out, unsigned value)
{
    char digits[10];
    size_t d = 0, n = 0;
    do {
        digits[d++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0u);
    while (d > 0u) {
        out[n++] = digits[--d];
    }
    return n;
}

static void log_sample(unsigned index, unsigned value)
{
    char line[32];
    size_t n = 0;
    for (const char *p = "sample "; *p != '\0'; p++) {
        line[n++] = *p;
    }
    n += number(line + n, index);
    line[n++] = ' ';
    line[n++] = '=';
    line[n++] = ' ';
    n += number(line + n, value);
    line[n++] = '\n';
    (void)rtt_write(line, n);
}

void __attribute__((noinline)) rtt_checkpoint(void)
{
    __asm__ volatile("" ::: "memory");
}

int main(void)
{
    rtt_init();
    (void)rtt_write("boot: control block ready\n", 26);
    for (unsigned i = 0; i < 3; i++) {
        log_sample(i, 100u + 7u * i);
    }
    rtt_checkpoint();
    for (unsigned i = 3; i < 23; i++) {
        log_sample(i, 100u + 7u * i);
    }
    rtt_checkpoint();
    plat_puts("done");
    plat_exit(0);
}
