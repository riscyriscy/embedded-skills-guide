/* Who owns a frame block, and how many bytes move when a block changes hands.
 *
 * A frame of 216 bytes is built in a block of a fixed pool. The sampler task copies five slots of
 * 40 bytes into the block (the one copy that cannot be avoided, because the DMA reuses its slots),
 * the process task finishes the frame in place, a queue passes the block to the link task, and the
 * UART DMA sends it from the same bytes. At each step one owner holds the block, and the pool
 * refuses a call from anyone else. When the pool is empty the oldest queued frame is dropped and
 * counted, as decision 0001 does for samples.
 *
 * Usage: ownership normal | outage | bug
 *   normal   1000 frames, a link that answers, one frame in ten sent twice
 *   outage   the same, with a link that is down for 3 s
 *   bug      the link task frees a block twice after a resend, which the pool must catch
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum { POOL = 6, FRAME = 216, BLOCK = 224, SLOT = 40, SLOTS_PER_FRAME = 5, FRAMES = 1000 };
enum { O_FREE, O_SAMPLER, O_PROCESS, O_QUEUE, O_UART, NOWNERS };
static const char *const OWNER[NOWNERS] = {"FREE", "SAMPLER", "PROCESS", "QUEUE", "UART"};

static unsigned char data[POOL][BLOCK];
static int owner[POOL];
static int violations, in_use, high_water, dropped;
static long copied;
static int fifo[POOL], fifo_n;

static void fail(int b, int who, const char *what)
{
    printf("violation: %s by %s on block %d, owner is %s\n", what, OWNER[who], b, OWNER[owner[b]]);
    violations++;
}

static int alloc(int who)
{
    for (int b = 0; b < POOL; b++) {
        if (owner[b] == O_FREE) {
            owner[b] = who;
            in_use++;
            high_water = in_use > high_water ? in_use : high_water;
            return b;
        }
    }
    return -1;
}

static void give(int b, int from, int to)
{
    if (owner[b] != from) {
        fail(b, from, "give");
        return;
    }
    owner[b] = to;
}

static void release(int b, int who)
{
    if (owner[b] != who) {
        fail(b, who, "free");
        return;
    }
    owner[b] = O_FREE;
    in_use--;
}

/* A write goes through the pool, which knows who may write. */
static void write_block(int b, int who, int offset, const void *src, int n)
{
    if (owner[b] != who) {
        fail(b, who, "write");
        return;
    }
    memcpy(&data[b][offset], src, (size_t)n);
    copied += n;
}

/* The process task works on the bytes where they are: nothing is copied, and only the owner may do
 * it. */
static unsigned char *use_block(int b, int who)
{
    if (owner[b] != who) {
        fail(b, who, "use");
        return NULL;
    }
    return data[b];
}

static void queue_put(int b)
{
    give(b, O_PROCESS, O_QUEUE);
    fifo[fifo_n++] = b;
}

static int queue_get(void)
{
    int b = fifo[0];

    memmove(fifo, fifo + 1, (size_t)(--fifo_n) * sizeof fifo[0]);
    give(b, O_QUEUE, O_UART);
    return b;
}

int main(int argc, char **argv)
{
    int outage = argc > 1 && strcmp(argv[1], "outage") == 0;
    int bug = argc > 1 && strcmp(argv[1], "bug") == 0;
    unsigned char slot[SLOT] = {0};
    unsigned seed = 12345;
    int sent = 0, on_wire = -1, wire_left = 0, resend_owed = 0;

    if (argc < 2) {
        fprintf(stderr, "usage: ownership normal | outage | bug\n");
        return 2;
    }
    for (int ms = 0; ms < FRAMES * 100 + 1000; ms++) {
        int link_up = !(outage && ms >= 30000 && ms < 33000);

        /* the link task: one frame on the wire at a time, 25 ms each, 74 ms when the frame is sent
         * twice */
        if (on_wire >= 0 && --wire_left == 0) {
            release(on_wire, O_UART);
            if (bug && sent == 5) {
                release(on_wire, O_UART); /* the mistake: the resend path frees the block again */
            }
            on_wire = -1;
            sent++;
        }
        if (on_wire < 0 && link_up && fifo_n > 0) {
            seed = seed * 1103515245u + 12345u;
            resend_owed = (seed >> 16) % 10 == 0;
            on_wire = queue_get();
            wire_left = resend_owed ? 74 : 25;
        }
        /* the sampler task: a slot every 20 ms, a frame every 100 ms */
        if (ms % 20 == 0 && ms < FRAMES * 100) {
            static int b = -1, filled;

            if (b < 0) {
                b = alloc(O_SAMPLER);
                if (b < 0) {
                    int old = fifo[0];

                    memmove(fifo, fifo + 1, (size_t)(--fifo_n) * sizeof fifo[0]);
                    give(old, O_QUEUE, O_FREE);
                    in_use--;
                    dropped++;
                    b = alloc(O_SAMPLER);
                }
                filled = 0;
            }
            write_block(b, O_SAMPLER, filled * SLOT, slot, SLOT);
            if (++filled == SLOTS_PER_FRAME) {
                give(b, O_SAMPLER, O_PROCESS);
                /* the process task finishes the frame in place: header, statistics, CRC */
                unsigned char *frame = use_block(b, O_PROCESS);
                if (frame != NULL) {
                    memset(frame + SLOTS_PER_FRAME * SLOT, 0, FRAME - SLOTS_PER_FRAME * SLOT);
                }
                queue_put(b);
                b = -1;
            }
        }
    }
    long by_value = copied + (long)FRAMES * 2 * FRAME;
    printf("frames %d, sent %d, dropped %d, ownership violations %d\n", FRAMES, sent, dropped,
           violations);
    printf("blocks in use at most %d of %d, pool %d bytes\n", high_water, POOL, POOL * BLOCK);
    printf("bytes copied between owners %ld, %ld for each frame\n", copied, copied / FRAMES);
    printf("a queue and a send buffer that copy would move %ld bytes, %ld for each frame, and need "
           "%d bytes\n",
           by_value, by_value / FRAMES, (POOL + 2) * FRAME);
    /* REQ-004: the pool keeps the newest 6 frames and counts the frames that it drops */
    return violations != 0;
}
