#ifndef RTT_LITE_H
#define RTT_LITE_H

#include <stddef.h>

/* A channel from the target to a debug probe, in the style of SEGGER RTT: a control block in RAM that starts with
   an identification string, and ring buffers that the program fills and the probe empties through the debug
   port, with no UART and no stopped core. The layout follows the public description of the SEGGER control block,
   so a host tool that finds the string can read the up buffer. This version has one up buffer and one down buffer
   and the policy "skip": a message that does not fit is dropped whole and counted. */

typedef struct {
    const char *name;
    char *buffer;
    unsigned size;
    volatile unsigned wr_off; /* written by the producer */
    volatile unsigned rd_off; /* written by the consumer */
    unsigned flags;
} rtt_buffer_t;

typedef struct {
    char id[16];
    int max_up;
    int max_down;
    rtt_buffer_t up[1];
    rtt_buffer_t down[1];
} rtt_control_t;

extern rtt_control_t rtt_cb;
extern volatile unsigned rtt_dropped;

void rtt_init(void);
/* Returns the number of bytes written, 0 when the message did not fit. */
size_t rtt_write(const char *data, size_t length);

#endif
