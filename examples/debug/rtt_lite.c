#include "rtt_lite.h"

#define UP_SIZE 128u

static char up_storage[UP_SIZE];
static char down_storage[16];

rtt_control_t rtt_cb;
volatile unsigned rtt_dropped;

void rtt_init(void)
{
    rtt_cb.max_up = 1;
    rtt_cb.max_down = 1;
    rtt_cb.up[0] = (rtt_buffer_t){"Terminal", up_storage, sizeof up_storage, 0, 0, 0};
    rtt_cb.down[0] = (rtt_buffer_t){"Terminal", down_storage, sizeof down_storage, 0, 0, 0};
    __asm__ volatile("dmb" ::: "memory");
    /* The identification string is written last, so that a probe that scans RAM never finds a half made block. */
    static const char id[] = "SEGGER RTT";
    for (unsigned i = 0; i < sizeof id; i++) {
        rtt_cb.id[i] = id[i];
    }
}

size_t rtt_write(const char *data, size_t length)
{
    rtt_buffer_t *b = &rtt_cb.up[0];
    unsigned wr = b->wr_off;
    unsigned rd = b->rd_off;
    unsigned free_bytes = (rd > wr) ? rd - wr - 1u : b->size - (wr - rd) - 1u;
    if (length > free_bytes) {
        rtt_dropped++;
        return 0;
    }
    for (size_t i = 0; i < length; i++) {
        b->buffer[wr] = data[i];
        if (++wr == b->size) {
            wr = 0;
        }
    }
    __asm__ volatile("dmb" ::: "memory");
    b->wr_off = wr; /* the probe sees the bytes only after this store */
    return length;
}
