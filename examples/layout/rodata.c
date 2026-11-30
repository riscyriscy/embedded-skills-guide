/* Four tables that look alike. The const ones stay in flash, in .rodata. The ones that are
   not const are copied to RAM at start-up, so each costs flash and RAM. They are global so
   that the compiler cannot prove that nothing writes them. */
#include <stdint.h>

#include "platform.h"

const uint16_t table_const[64] = {1, 2, 3};
uint16_t table_plain[64] = {1, 2, 3};
const char *const names_const[] = {"alpha", "beta", "gamma", "delta"};
const char *names_plain[] = {"alpha", "beta", "gamma", "delta"};

volatile unsigned index_in;
volatile unsigned sink;

int main(void)
{
    sink = table_const[index_in] + table_plain[index_in];
    plat_puts(names_const[index_in]);
    plat_puts(names_plain[index_in]);
    plat_exit(0);
}
