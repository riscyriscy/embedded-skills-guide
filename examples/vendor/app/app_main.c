#include <stdint.h>
#include "chip_hal.h"

uint16_t sensor_read(void);

int app_poll(uint8_t count)
{
    int result = chip_wait(count);
    uint16_t value = sensor_read();
    return result + (int)value;
}
