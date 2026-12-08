#!/bin/bash
# Builds the kernel for the runs of Chapter 13 of Volume 2: the options of kernel.fragment of the image, the
# timers of realtime/kernel-hrt.fragment, and the options of kernel-trace.fragment in this directory.
# Usage: LINUX_SRC=... examples/linux/trace/build.sh [output directory]
set -eu
here=$(cd "$(dirname "$0")" && pwd)
linux=$(cd "$here/.." && pwd)
root=$(cd "$here/../../.." && pwd)
out=${1:-$root/build/linux-trace}
: "${LINUX_SRC:?set LINUX_SRC to a kernel source tree}"
cross=aarch64-linux-gnu-
mkdir -p "$out"
out=$(cd "$out" && pwd)
make -C "$LINUX_SRC" ARCH=arm64 CROSS_COMPILE=$cross tinyconfig
"$LINUX_SRC/scripts/kconfig/merge_config.sh" -m -O "$LINUX_SRC" "$LINUX_SRC/.config" "$linux/kernel.fragment" \
    "$linux/hw/kernel-hw.fragment" "$linux/dt/kernel-dt.fragment" "$linux/realtime/kernel-hrt.fragment" "$here/kernel-trace.fragment"
make -C "$LINUX_SRC" ARCH=arm64 CROSS_COMPILE=$cross olddefconfig
grep -E "^CONFIG_(FTRACE|FUNCTION_TRACER|FUNCTION_GRAPH_TRACER|SCHED_TRACER|IRQSOFF_TRACER|PERF_EVENTS|HIGH_RES_TIMERS)=" "$LINUX_SRC/.config"
make -C "$LINUX_SRC" ARCH=arm64 CROSS_COMPILE=$cross -j"${JOBS:-2}" Image
cp "$LINUX_SRC/arch/arm64/boot/Image" "$out/Image"
cp "$LINUX_SRC/.config" "$out/kernel.config"
ls -l "$out"
