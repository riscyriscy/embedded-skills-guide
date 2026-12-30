#ifndef SMELLS_H
#define SMELLS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The limits of the accepted counts. Neither limit is itself accepted. */
typedef struct {
    uint16_t above;
    uint16_t below;
} window_t;

int process(const uint16_t *s, size_t n, int lo, int hi, bool f, uint16_t *out);

size_t adc_to_millivolts(const uint16_t *counts, size_t n, const window_t *window, uint16_t *mv);

#endif
