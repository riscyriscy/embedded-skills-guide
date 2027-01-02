#!/bin/bash
# Links fmt.c with newlib-nano and with picolibc and prints the size of each image.
# Usage: examples/size/fmt_sizes_picolibc.sh
set -eu
here=$(cd "$(dirname "$0")" && pwd)
base="arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os -ffunction-sections -fdata-sections -Wl,--gc-sections"
nano="$base --specs=nano.specs --specs=nosys.specs"
pico="$base --specs=picolibc.specs --oslib=semihost"
printf '%-42s %6s %5s %5s\n' variant text data bss
run() {
    label=$1; cc=$2; shift 2
    $cc "$@" "$here/fmt.c" -o /tmp/fmt.elf > /dev/null 2>&1
    arm-none-eabi-size /tmp/fmt.elf | awk -v l="$label" 'NR == 2 { printf "%-42s %6d %5d %5d\n", l, $1, $2, $3 }'
}
run "newlib-nano, hand-written conversion" "$nano" -DMODE=0
run "newlib-nano, snprintf %d" "$nano" -DMODE=1
run "newlib-nano, snprintf %f, with float" "$nano" -DMODE=2 -Wl,-u,_printf_float
run "picolibc, hand-written conversion" "$pico" -DMODE=0
run "picolibc, snprintf %d" "$pico" -DMODE=1
run "picolibc, snprintf %f" "$pico" -DMODE=2
run "picolibc, snprintf %d, integer printf" "$pico" -DMODE=1 -DPICOLIBC_INTEGER_PRINTF_SCANF
run "picolibc, snprintf %d, minimal printf" "$pico" -DMODE=1 -DPICOLIBC_MINIMAL_PRINTF_SCANF
