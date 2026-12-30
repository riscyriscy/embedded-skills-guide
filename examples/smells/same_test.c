/* Runs both versions on every 16 bit input and compares what they write. */
#include <stdio.h>
#include <string.h>

#include "smells.h"

enum { COUNT = 65536 };

static uint16_t in[COUNT], before[COUNT], after[COUNT];

int main(void)
{
    static const window_t windows[] = {{0, 4096}, {100, 4000}, {2000, 2002}, {3000, 1000}};
    const size_t settings = 1 + sizeof windows / sizeof windows[0];
    unsigned differences = 0;

    for (size_t i = 0; i < COUNT; i++) {
        in[i] = (uint16_t)i;
    }
    for (size_t s = 0; s < settings; s++) {
        const window_t *w = s == 0 ? NULL : &windows[s - 1];
        const int lo = w != NULL ? w->above : 0;
        const int hi = w != NULL ? w->below : 0;
        const int n_before = process(in, COUNT, lo, hi, w != NULL, before);
        const size_t n_after = adc_to_millivolts(in, COUNT, w, after);
        if ((size_t)n_before != n_after || memcmp(before, after, n_after * sizeof after[0]) != 0) {
            differences++;
        }
        printf("setting %zu: %d and %zu values\n", s, n_before, n_after);
    }
    printf("%zu settings, %u with a difference\n", settings, differences);
    return differences != 0;
}
