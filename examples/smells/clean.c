/* The same conversion with the smells removed. */
#include <stddef.h>
#include <stdint.h>

#include "smells.h"

enum { ADC_FULL_SCALE = 4095, VREF_MV = 3300 };

static uint16_t counts_to_mv(uint16_t counts)
{
    return (uint16_t)(((uint32_t)counts * VREF_MV) / ADC_FULL_SCALE);
}

static bool accepted(uint16_t counts, const window_t *window)
{
    if (counts > ADC_FULL_SCALE) {
        return false;
    }
    return window == NULL || (counts > window->above && counts < window->below);
}

size_t adc_to_millivolts(const uint16_t *counts, size_t n, const window_t *window, uint16_t *mv)
{
    if (counts == NULL || mv == NULL) {
        return 0;
    }
    size_t written = 0;
    for (size_t i = 0; i < n; i++) {
        if (accepted(counts[i], window)) {
            mv[written++] = counts_to_mv(counts[i]);
        }
    }
    return written;
}
