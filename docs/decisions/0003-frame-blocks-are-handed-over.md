# 0003 A frame is built in one block that is handed over, not copied

Status: accepted.

## Context

A frame of 216 bytes passes from the sampler through the process task and a queue to the
UART DMA. A design that gives each stage its own buffer moves 632 bytes for each frame and
needs 1728 bytes of RAM for the buffers. `design/ownership.c` runs both and prints the
totals.

## Decision

A pool of 6 blocks of 224 bytes. A block has exactly one owner at any time: FREE, SAMPLER,
PROCESS, QUEUE or UART. A handover passes the 4-byte index of the block through a queue or a
notification. The sampler copies 200 bytes into the block, which is the one copy that cannot
be avoided, and nothing else copies the frame. When the pool is empty the oldest queued
frame is dropped and counted.

## Consequences

200 bytes are copied for each frame and the pool needs 1344 bytes. A task that frees or
writes a block that it does not own is a defect, and the model stops on it. Six blocks keep
600 ms of frames while the link is down, which is REQ-004. A longer outage drops the oldest
frames and reports the count in the next STATUS.
