# Tracing and profiling a Linux image

Chapter 13 of Volume 2 runs ftrace, perf and cyclictest in the QEMU machine `virt` (arm64).

| File | Purpose |
|------|---------|
| `kernel-trace.fragment` | kernel options for ftrace, the latency tracers and perf, on top of the image options |
| `build.sh` | builds the kernel with the fragments of the image, of `../realtime` and of this directory |
| `tools.sh` | builds static arm64 `perf` (with libelf), `cyclictest`, and `hot` and `hot_fast` from `../../size/hot.c` |
| `init` | the script that runs in the virtual machine: tracefs, function and function_graph tracers, `wakeup_rt` and `irqsoff` with cyclictest, perf stat, record and report |
| `run.sh` | packs an initramfs with BusyBox and these programs and starts QEMU |

Run: `LINUX_SRC=... examples/linux/trace/build.sh`, then `examples/linux/trace/tools.sh` with the five source
variables, then `examples/linux/trace/run.sh build/linux-trace/Image <busybox> build/linux-trace/cyclictest
build/linux-trace/perf build/linux-trace/hot build/linux-trace/hot_fast`.

The virtual machine has no performance counters, so perf uses the software events `task-clock` and `cpu-clock`.
The times are those of the virtual clock (`-icount shift=5,sleep=on`) and the tracers slow the kernel down,
so the output shows where the time goes, not how long a real part would take. The maximum latency changes
from run to run.
