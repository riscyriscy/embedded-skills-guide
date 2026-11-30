/* Header of a vendor SDK, kept as delivered. */
#ifndef CHIP_HAL_H
#define CHIP_HAL_H

#include <stdint.h>

#define CHIP_BASE      0x40010000
#define CHIP_REG(off)  (*(volatile uint32_t *)(CHIP_BASE + off))
#define CHIP_CTRL      CHIP_REG(0x00)
#define CHIP_STATUS    CHIP_REG(0x04)
#define CHIP_DATA      CHIP_REG(0x08)
#define CHIP_READY     (1 << 31)
#define CHIP_MAX(a, b) (a > b ? a : b)

typedef union {
    uint32_t word;
    struct { uint8_t lo, hi; uint16_t pad; };
} chip_sample_t;

static inline uint16_t chip_scale(int32_t raw, int shift)
{
    return raw >> shift;
}

static inline int chip_wait(int tries)
{
    int status;
    while (tries--) {
        if (CHIP_STATUS & CHIP_READY) return 0;
    }
    return status;
}

#endif
