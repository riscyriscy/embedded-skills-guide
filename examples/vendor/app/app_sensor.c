#include <stdint.h>
#include "chip_hal.h"

static uint16_t last;

uint16_t sensor_read(void)
{
    chip_sample_t s;
    // cppcheck-suppress misra-c2012-11.4 ; DEV-7 register address in CHIP_REG
    s.word = CHIP_DATA;
    last = chip_scale((int32_t)s.word, 4);
    return last;
}

uint8_t sensor_ready(void)
{
    return CHIP_STATUS & CHIP_READY;
}

uint32_t sensor_limit(uint32_t a, uint32_t b)
{
    return CHIP_MAX(a, b) + 1u;
}
