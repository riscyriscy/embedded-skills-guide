/* The timing of the sample buffer: DMA slots, the interrupt, the sampler and a stall of the CPU.
 *
 * The ADC runs at 1000 Hz and the DMA writes the samples into a ring of slots of 20 samples, so one
 * slot fills in 20 ms and raises an interrupt when it is full. The sampler task copies the slot
 * into the frame block. The DMA does not wait for the CPU: it starts to overwrite a slot when it
 * comes round to it again, NSLOT - 1 slots after the slot filled. The program prints, for each
 * slot, when it was full, when the copy ended, the last moment at which the copy may end, and the
 * margin.
 *
 * Usage: dma_timing <slots> <stall_ms> <stall_start_ms>
 *        dma_timing <slots> sweep    the longest stall that loses no sample, wherever it starts
 *   a stall of 0 ms runs without one. A stall is a time in which no code runs, such as the erase of
 * a flash sector on a part that stops the processor while it erases.
 *
 * The figures are budgets and one measurement: in the runs of Chapter 5 the path from the interrupt
 * to the task took 179 cycles of a 25 MHz counter, which is 224 instructions, and the model charges
 * 224 cycles at 64 MHz for it. The work times of the tasks are the budgets that the implementation
 * has to meet.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    SAMPLES = 20,      /* samples in a slot, REQ-001: 1000 Hz */
    SLOT_MS = SAMPLES, /* one slot fills in 20 ms at 1000 Hz */
    CPU_MHZ = 64,
    IRQ_CYCLES = 224,  /* interrupt to task, 224 instructions at one cycle each (Chapter 5) */
    SAMPLER_US = 200,  /* budget: copy 40 bytes into the frame block */
    ERASE_MS = 40,     /* REQ-006: the longest erase of one flash sector */
    SHOW = 8
};

static void print_ms(long ns)
{
    long us = (ns + 500) / 1000;

    printf("%4ld.%03ld", us / 1000, us % 1000);
}

static void print_margin(long ns)
{
    long us = (ns < 0 ? -ns + 500 : ns + 500) / 1000;

    char buf[24];

    (void)snprintf(buf, sizeof buf, "%s%ld.%03ld", ns < 0 ? "-" : "", us / 1000, us % 1000);
    printf("%9s", buf);
}

/* Runs the first SHOW slots. Returns the number of slots that were overwritten before the copy. */
static int run(int nslot, long stall, long stall_at, int show, long *least_out)
{
    long latency = (long)IRQ_CYCLES * 1000L / CPU_MHZ;
    long free_at = 0, least = 0;
    int lost_slots = 0;

    if (show) {
        printf("slot   full(ms)  copy ends  last(ms)  margin(ms)  result\n");
    }
    for (int k = 0; k < SHOW; k++) {
        long full = (long)(k + 1) * SLOT_MS * 1000000L;
        long start = full + latency;
        if (start < free_at) {
            start = free_at;
        }
        if (stall > 0 && start >= stall_at && start < stall_at + stall) {
            start = stall_at + stall + latency;
        }
        long copy_end = start + (long)SAMPLER_US * 1000L;
        free_at = copy_end;
        long last = full + (long)(nslot - 1) * SLOT_MS * 1000000L;
        long margin = last - copy_end;
        lost_slots += margin < 0;
        if (k == 0 || margin < least) {
            least = margin;
        }
        if (show) {
            printf("%4d  ", k);
            print_ms(full);
            printf("  ");
            print_ms(copy_end);
            printf("  ");
            print_ms(last);
            printf("  ");
            print_margin(margin);
            printf("  %s\n", margin < 0 ? "overwritten before the copy" : "copied");
        }
    }
    *least_out = least;
    return lost_slots;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[2], "sweep") == 0) {
        /* the longest stall that loses no sample whenever in the cycle it starts */
        int nslot = atoi(argv[1]);
        long longest = 0;

        for (long stall = 100000L; stall <= 200000000L; stall += 100000L) {
            int ok = 1;
            for (long at = 0; at < 2L * SLOT_MS * 1000000L && ok; at += 100000L) {
                long least;
                ok = run(nslot, stall, at, 0, &least) == 0;
            }
            if (!ok) {
                break;
            }
            longest = stall;
        }
        printf("slots %d: the longest stall with no lost sample, at any start, is %ld.%01ld ms\n",
               nslot, longest / 1000000L, longest % 1000000L / 100000L);
        /* REQ-006: a flash erase of 40 ms must not lose a sample */
        printf("an erase of %d ms %s\n", ERASE_MS,
               longest >= ERASE_MS * 1000000L ? "is tolerated" : "loses samples");
        return longest < ERASE_MS * 1000000L;
    }
    if (argc != 4) {
        fprintf(stderr, "usage: dma_timing <slots> <stall_ms> <stall_start_ms> | <slots> sweep\n");
        return 2;
    }
    int nslot = atoi(argv[1]);
    long stall = atol(argv[2]) * 1000000L;
    long stall_at = atol(argv[3]) * 1000000L;
    long latency = (long)IRQ_CYCLES * 1000L / CPU_MHZ;
    long least;

    printf("slots %d of %d samples, one slot fills in %d ms\n", nslot, SAMPLES, SLOT_MS);
    printf("interrupt to task %ld.%ld us (%d cycles at %d MHz), copy %d us\n",
           (latency + 50) / 1000, (latency + 50) % 1000 / 100, IRQ_CYCLES, CPU_MHZ, SAMPLER_US);
    if (stall > 0) {
        printf("the CPU stops for %ld ms from %ld ms\n", stall / 1000000L, stall_at / 1000000L);
    }
    int lost = run(nslot, stall, stall_at, 1, &least);
    printf("slots overwritten %d, samples lost %d, least margin", lost, lost * SAMPLES);
    print_margin(least);
    printf(" ms\n");
    /* REQ-001 and REQ-006: the sampler loses no sample, also while a sector is erased */
    return lost != 0;
}
