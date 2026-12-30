# examples/debug

Programs and gdb command files for Chapter 10 of Volume 2.

| File | Purpose |
|---|---|
| `lookup.c` | a lookup that returns NULL; crash.gdb and cond.gdb find it |
| `stuck.c` | two threads: `hang` deadlocks them (read it with gcore), `check` fails an assert and leaves a core file |
| `overrun.c` | a string copy that overwrites its neighbour; watch.gdb finds it |
| `fault_demo.c` | faults of a Cortex-M4 (bus error, division by zero, bad instruction set state) |
| `fault_startup.c` | start-up code with a fault handler that saves the stacked registers |
| `cmfault.py` | gdb command that decodes the fault status registers from the saved copy |
| `fault.gdb` | the gdb session for tools/debug_qemu.sh |
| `rtt_lite.h`, `rtt_lite.c`, `rtt_demo.c` | a channel in the style of SEGGER RTT: a control block and a ring buffer in RAM that the program fills (Chapter 14) |
| `rtt_read.py`, `rtt.gdb`, `rtt.sh` | the host side as a gdb script, and the script that builds the demo for the Cortex-M4, runs it in QEMU and reads the channel through the gdb stub |

Build the Cortex-M4 image and start the session:

```
PLAT_OPTS="-g -O1" OUT=/tmp/fault.elf STARTUP=examples/debug/src/fault_startup.c \
    examples/run.sh m4 -g -O0 -DFAULT_KIND=1 -DENABLE_FAULT_HANDLERS examples/debug/src/fault_demo.c
tools/debug_qemu.sh /tmp/fault.elf examples/debug/fault.gdb
```

Build the two-thread example and read its core file (from the repository root):

```
gcc -g -O0 -pthread -o stuck examples/debug/src/stuck.c
ulimit -c unlimited
./stuck check
gdb -q -batch -ex "thread apply all bt" ./stuck core
```
