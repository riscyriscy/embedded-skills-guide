/* An adapter gives a driver with its own names and formats the interface that the controller of
   examples/practice expects, so controller.c is built unchanged. */
#include <stdint.h>
#include <stdio.h>

#include "controller.h"

/* The vendor driver, simulated here: status codes and a 12 bit result in the upper bits. */
typedef enum { VADC_OK, VADC_TIMEOUT } vadc_status_t;
typedef struct {
    const uint16_t *results; /* 0xFFFF stands for a conversion that times out */
    unsigned count, pos;
} vadc_t;

static vadc_status_t vadc_convert(vadc_t *h, uint8_t channel, uint16_t *left_aligned)
{
    (void)channel;
    uint16_t r = h->results[h->pos < h->count ? h->pos : h->count - 1u];
    h->pos++;
    if (r == 0xFFFFu) {
        return VADC_TIMEOUT;
    }
    *left_aligned = r;
    return VADC_OK;
}

/* The adapter: what the driver needs to know, and one function with the shape of adc_ops. */
struct vadc_adapter {
    vadc_t *driver;
    uint8_t channel;
};

static int vadc_adapter_read(void *ctx, int16_t *value)
{
    struct vadc_adapter *a = ctx;
    uint16_t raw = 0;
    if (vadc_convert(a->driver, a->channel, &raw) != VADC_OK) {
        return -1;
    }
    *value = (int16_t)(raw >> 4);
    return 0;
}

int main(void)
{
    static const uint16_t results[] = {0x7D00, 0x0640, 0xFFFF, 0xFFFF, 0xFFFF};
    vadc_t driver = {results, 5, 0};
    struct vadc_adapter adapter = {&driver, 3};
    const struct adc_ops ops = {vadc_adapter_read, &adapter};
    struct controller c;

    ctl_init(&c, &ops);
    (void)ctl_handle(&c, EV_START);
    (void)ctl_handle(&c, EV_READY);
    for (unsigned i = 0; i < 5; i++) {
        ctl_step(&c);
        printf("step %u: %-8s last=%d\n", i, ctl_state_name(c.state), c.last);
    }
    return 0;
}
