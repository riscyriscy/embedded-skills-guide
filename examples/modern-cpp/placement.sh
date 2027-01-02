#!/bin/bash
# Runs placement.cpp on the target as written, with a misaligned slot at -Os and at -O0, and with too
# little storage, and then on the host under UndefinedBehaviorSanitizer with the misaligned slot.
# Usage: examples/modern-cpp/placement.sh
set -u
root=$(git rev-parse --show-toplevel)
cd "$root" || exit 1
src=examples/modern-cpp/placement.cpp
base=(-std=c++20 -fno-exceptions -fno-rtti -Wall -Wextra)
for variant in "-Os" "-Os -DSLOT=1" "-O0 -DSLOT=1" "-Os -DSMALL=1"; do
    echo "== target $variant"
    # shellcheck disable=SC2086
    timeout 5 examples/run.sh m4 "${base[@]}" $variant $src 2>&1 | grep -oE '\[-W[a-z=-]+\]|^pump (works|destroyed)'
    echo "exit status ${PIPESTATUS[0]}"
done
echo "== host, -Os -DSLOT=1 -fsanitize=undefined"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
gcc -c -Iplatform/include platform/host/platform_host.c -o "$work/platform.o"
g++ "${base[@]}" -Os -fsanitize=undefined -DSLOT=1 -Iplatform/include $src "$work/platform.o" -o "$work/placement"
report=$("$work/placement" 2>&1)
echo "runtime errors: $(echo "$report" | grep -c 'runtime error')"
echo "$report" | grep -m1 'runtime error' | sed 's|.*/||; s/0x[0-9a-f]* //; s/, which requires.*//'
echo "$report" | grep pump
