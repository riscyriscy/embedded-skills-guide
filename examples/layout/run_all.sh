#!/bin/bash
# Builds and runs the programs of examples/layout on the Cortex-M4 of QEMU and prints their output.
# Usage: examples/layout/run_all.sh
set -u
root=$(git rev-parse --show-toplevel)
cd "$root" || exit 1
dir=examples/layout
export STARTUP=$dir/startup_layout.c LD_SCRIPT=$dir/layout.ld
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

echo "== rodata"
OUT=$tmp/rodata.elf examples/run.sh m4 -Os $dir/rodata.c
arm-none-eabi-nm -S "$tmp/rodata.elf" | grep -E ' (table_|names_)' | sort -k4
arm-none-eabi-objdump -h "$tmp/rodata.elf" | grep -E ' \.(rodata|data) '

echo "== fast"
OUT=$tmp/fast.elf examples/run.sh m4 -Os $dir/fast_ram.c
arm-none-eabi-objdump -h "$tmp/fast.elf" | grep -E ' \.(data|fast) '

echo "== stack overflow, project layout with 2 KiB of RAM"
sed '/ RAM /s/LENGTH = [0-9]*K/LENGTH = 2K/' platform/arm-m4/link.ld > "$tmp/link_2k.ld"
LD_SCRIPT=$tmp/link_2k.ld STARTUP=platform/arm-m4/startup.c examples/run.sh m4 -Os -DGUARD=0 $dir/stack_overflow.c

echo "== stack overflow, layout.ld with a guard"
examples/run.sh m4 -Os -DGUARD=1 $dir/stack_overflow.c

echo "== vector table in RAM"
examples/run.sh m4 -Os $dir/vtor.c
