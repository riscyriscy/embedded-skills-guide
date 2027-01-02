#!/bin/sh
# Chapter 1 of Volume 2: the flag that publishes a structure, with ThreadSanitizer on the
# build machine and the instructions for the flag on a Cortex-M4 and on aarch64.
set -eu
cd "$(dirname "$0")/src"
out=${OUT:-/tmp/publish_build}
mkdir -p "$out"
for order in ACQREL RELAXED SEQ_CST; do
    case $order in
    ACQREL) define="" ;;
    *) define="-DORDER_$order" ;;
    esac
    # shellcheck disable=SC2086
    gcc -O1 -g -fsanitize=thread $define publish.c -o "$out/publish" -pthread
    echo "== $order"
    "$out/publish" 2>&1 | grep -E "^temperature|WARNING|Location|Previous write|Read of" |
        sed 's/ (pid=[0-9]*)//; s/ at 0x[0-9a-f]* by/ by/; s/ of size [0-9]* at 0x[0-9a-f]*//' || true
done
# shellcheck disable=SC2016
filter='/<(publish|consume)>:/ {fn = $2}
/[ \t](dmb|ldar|stlr)[ \t]/ {print "  " fn " " $2 " " $3; n++}
END {print "  barrier instructions:", n + 0}'
for order in RELAXED ACQREL SEQ_CST; do
    case $order in
    ACQREL) define="" ;;
    *) define="-DORDER_$order" ;;
    esac
    echo "== Cortex-M4, $order"
    # shellcheck disable=SC2086
    arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -O2 -DNO_MAIN $define -c publish.c -o "$out/m4.o"
    arm-none-eabi-objdump -d --no-show-raw-insn "$out/m4.o" | awk "$filter"
    echo "== aarch64, $order"
    # shellcheck disable=SC2086
    aarch64-linux-gnu-gcc -O2 -DNO_MAIN $define -c publish.c -o "$out/a64.o"
    aarch64-linux-gnu-objdump -d --no-show-raw-insn "$out/a64.o" | awk "$filter"
done
