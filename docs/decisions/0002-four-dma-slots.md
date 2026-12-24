# 0002 The ADC fills four DMA slots of 20 samples

Status: accepted.

## Context

REQ-001 asks for 1000 Hz and no lost sample. REQ-006 allows a flash erase of 40 ms that
stops the processor. The DMA writes one slot of 20 samples in 20 ms and starts to overwrite
a slot when it comes round to it again. With N slots the sampler must finish a copy within
(N - 1) x 20 ms of the slot being full. `design/dma_timing.c` gives the longest stall that
loses no sample: 19.7 ms for 2 slots, 39.7 ms for 3 and 59.7 ms for 4.

## Decision

Four slots of 20 samples, 160 bytes of RAM. The sampler reads a free-running slot counter as
well as the slot-full notification and compares it with the number of slots that it has
copied. A difference of more than three, one less than the number of slots, means that the
DMA has overwritten a slot before the copy, which is reported to the supervisor as a fault.

## Consequences

The erase of 40 ms leaves a margin of 34.8 ms. Two slots would have cost 80 bytes less and
lost 20 samples at every erase. Three slots miss by 0.3 ms and are rejected. A longer erase
than 59.7 ms needs a part whose flash does not stop the processor, or a larger count of
slots.
