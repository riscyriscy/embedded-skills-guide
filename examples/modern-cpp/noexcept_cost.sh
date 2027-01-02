#!/bin/bash
# Compiles noexcept_cost.cpp with and without -fno-exceptions and prints the section sizes of the object file.
# Usage: examples/modern-cpp/noexcept_cost.sh
set -u
cd "$(dirname "$0")" || exit 1
cpu=(-mcpu=cortex-m4 -mthumb -O1 -std=c++20 -ffunction-sections)
printf '%-28s %6s %9s %9s\n' build .text .ARM.extab .ARM.exidx
for flags in "" "-fno-exceptions"; do
    obj=$(mktemp --suffix=.o)
    # shellcheck disable=SC2086
    arm-none-eabi-g++ "${cpu[@]}" $flags -c noexcept_cost.cpp -o "$obj"
    sizes=$(arm-none-eabi-size -A "$obj" | awk '
        /^\.text/ {t += $2} /\.ARM\.extab/ {e += $2} /\.ARM\.exidx/ {x += $2}
        END {printf "%6d %9d %9d", t, e, x}')
    printf '%-28s %s\n' "${flags:-(exceptions on)}" "$sizes"
    rm -f "$obj"
done
echo
echo "with a throw in the file:"
arm-none-eabi-g++ "${cpu[@]}" -fno-exceptions -DTHROWS -c noexcept_cost.cpp -o /dev/null 2>&1 | head -2
