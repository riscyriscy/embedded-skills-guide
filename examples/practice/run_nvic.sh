#!/bin/bash
# Runs the NVIC programs of examples/practice on the Cortex-M4 of QEMU, and prints the code that each
# memory order of C11 atomics produces on that core.
# Usage: examples/practice/run_nvic.sh
set -u
root=$(git rev-parse --show-toplevel)
cd "$root" || exit 1
dir=examples/practice
export STARTUP=$dir/startup_nvic.c

echo "== nvic_nesting"
examples/run.sh m4 -Os $dir/nvic_nesting.c
echo "== critical"
examples/run.sh m4 -Os $dir/critical.c

echo "== atomic_orders"
obj=$(mktemp --suffix=.o)
trap 'rm -f "$obj"' EXIT
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os -std=c17 -ffunction-sections -c $dir/atomic_orders.c -o "$obj"
arm-none-eabi-objdump -d --no-show-raw-insn "$obj" |
    awk '/^[0-9a-f]+ <[a-z_]+>:/ {name = $2; gsub(/[<>:]/, "", name); order[++n] = name; next}
         /\tdmb/ {dmb[name]++}
         /\tldrex/ {loop[name] = "ldrex/strex loop"}
         END {for (i = 1; i <= n; i++) printf "%-14s dmb %d  %s\n", order[i], dmb[order[i]], loop[order[i]]}'
