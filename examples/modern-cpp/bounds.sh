#!/bin/bash
# Reads one element past a four byte array through std::array, std::span and at(), with exceptions
# off, and prints what each variant does on the target and how large its code is.
# Usage: examples/modern-cpp/bounds.sh
set -u
root=$(git rev-parse --show-toplevel)
cd "$root" || exit 1
opts=(-std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra)
printf '%-28s %-40s %s\n' variant result "text bytes"
run() {
    local label=$1; shift
    local elf out
    elf=$(mktemp --suffix=.elf)
    out=$(OUT=$elf examples/run.sh m4 "${opts[@]}" "$@" examples/modern-cpp/bounds.cpp 2>&1 | tail -1)
    printf '%-28s %-40s %s\n' "$label" "$out" "$(arm-none-eabi-size "$elf" | awk 'NR==2 {print $1}')"
    rm -f "$elf"
}
run "std::array operator[]" -DACCESS=0
run "std::span operator[]" -DACCESS=1
run "std::array at()" -DACCESS=2
run "operator[] + assertions" -DACCESS=0 -D_GLIBCXX_ASSERTIONS
run "span [] + assertions" -DACCESS=1 -D_GLIBCXX_ASSERTIONS
run "at() + assertions" -DACCESS=2 -D_GLIBCXX_ASSERTIONS
