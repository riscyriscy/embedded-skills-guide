#!/bin/bash
# Usage: run.sh Image busybox cyclictest perf hot hot_fast
# Runs the script init next to this file in QEMU. The kernel is the one of build.sh in this directory, the other
# five files are static arm64 programs: BusyBox, cyclictest, perf and the program hot of examples/size/hot.c
# without and with -DFAST.
# The virtual clock is driven by the instruction counter (-icount shift=5,sleep=on), as in
# examples/linux/realtime/latency.sh, so the times that the tools report belong to the virtual machine
# and show the shape of a problem, not the speed of a real part.
set -eu
kernel=$1; busybox=$2; cyclictest=$3; perf=$4; hot=$5; hot_fast=$6
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/root/bin" "$work/root/usr/bin"
cp "$busybox" "$work/root/bin/busybox"
cp "$cyclictest" "$work/root/usr/bin/cyclictest"
cp "$perf" "$work/root/usr/bin/perf"
cp "$hot" "$work/root/usr/bin/hot"
cp "$hot_fast" "$work/root/usr/bin/hot_fast"
cp "$here/init" "$work/root/init"
(cd "$work/root" && find . | cpio -o -H newc --quiet | gzip -9 > "$work/initramfs.cpio.gz")
timeout -s KILL "${TIMEOUT:-300}" qemu-system-aarch64 -machine virt -cpu cortex-a57 -m 128 -smp 1 -nographic -no-reboot -net none \
    -icount shift=5,sleep=on -kernel "$kernel" -initrd "$work/initramfs.cpio.gz" \
    -append "console=ttyAMA0 rdinit=/init" < /dev/null 2>&1 | tr -d '\r' | sed -n '/^sensorfw# /,/^DONE/p'
