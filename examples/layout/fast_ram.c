/* Code and data in a second RAM. The section names .fast.text and .fast.data go to the FAST
   region of layout.ld, which is at 0x01000000 on this machine. Flash holds their initial
   contents, and the start-up code copies them to FAST before main runs. */
#include <stdint.h>

#include "platform.h"

#define FAST_DATA __attribute__((section(".fast.data")))
#define FAST_CODE __attribute__((section(".fast.text"), noinline))

FAST_DATA uint32_t fast_table[8] = {1, 2, 3, 4, 5, 6, 7, 8};
FAST_DATA uint32_t fast_total = 100;
uint32_t slow_total = 100;

FAST_CODE uint32_t fast_sum(const uint32_t *values, unsigned count)
{
    uint32_t sum = 0;
    for (unsigned i = 0; i < count; i++) {
        sum += values[i];
    }
    return sum;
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
    hex("fast_table at ", (uint32_t)(uintptr_t)fast_table);
    hex("fast_sum at   ", (uint32_t)(uintptr_t)&fast_sum);
    hex("slow_total at ", (uint32_t)(uintptr_t)&slow_total);
    fast_total += fast_sum(fast_table, 8);
    slow_total += fast_sum(fast_table, 8);
    hex("fast_total    ", fast_total);
    hex("slow_total    ", slow_total);
    plat_exit(fast_total == slow_total ? 0 : 1);
}
