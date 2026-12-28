# examples/patterns

Programs for the sections on design patterns in the Embedded Skills Guide: Chapter 17 of Volume 1 (debounce and adapter) and Chapter 4 of Volume 2 (publish and subscribe). All run on the host.

| File | Purpose |
|---|---|
| `debounce.c` | a level is reported only after several samples in a row agree |
| `adapter.c` | a driver with its own interface is given the `adc_ops` shape of `examples/practice/controller.h` |
| `pubsub.c` | a fixed table of subscribers, so that the publisher names no consumer |

Run from the root of the repository:

```
gcc -std=c99 -Wall -Wextra examples/patterns/debounce.c -o /tmp/debounce && /tmp/debounce
gcc -std=c99 -Wall -Wextra -Iexamples/practice examples/patterns/adapter.c \
    examples/practice/controller.c -o /tmp/adapter && /tmp/adapter
gcc -std=c99 -Wall -Wextra examples/patterns/pubsub.c -o /tmp/pubsub && /tmp/pubsub
```
