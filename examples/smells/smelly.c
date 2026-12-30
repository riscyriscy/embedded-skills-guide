/* Converts ADC counts to millivolts. It works, and it is hard to change. */
#include <stddef.h>
#include <stdint.h>

#include "smells.h"

int process(const uint16_t *s, size_t n, int lo, int hi, bool f, uint16_t *out)
{
    int k = 0;
    if (s != NULL) {
        if (out != NULL) {
            for (size_t i = 0; i < n; i++) {
                if (s[i] <= 4095) {
                    if (f) {
                        if (s[i] > lo && s[i] < hi) {
                            out[k++] = (uint16_t)((s[i] * 3300UL) / 4095);
                        }
                    } else {
                        out[k++] = (uint16_t)((s[i] * 3300UL) / 4095);
                    }
                }
            }
        }
    }
    return k;
}
