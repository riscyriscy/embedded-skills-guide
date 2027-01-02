#!/bin/bash
# Runs three analyzers over the application files of this directory and gates the result on a baseline.
# usage: check.sh [update]
set -u
cd "$(dirname "$0")" || exit 1
out=build/findings
rm -rf "$out"; mkdir -p "$out"
flags=(-std=c17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wundef -Wcast-qual)

# GCC writes one SARIF file for each source file into the current directory.
(cd "$out" && for f in ../../app/*.c; do
    gcc "${flags[@]}" -I ../../sdk -c -o /dev/null \
        -fdiagnostics-format=sarif-file "$f" 2> /dev/null
done)

clang-tidy --quiet --config='{}' --checks='-*,bugprone-*,cert-*,clang-analyzer-*' \
    app/*.c -- -std=c17 -Isdk > "$out/tidy.txt" 2> /dev/null

cppcheck --enable=warning,style,portability -q -Isdk app sdk \
    --template='{file}:{line}:{column}: {severity}: {message} [{id}]' \
    2> "$out/cppcheck.txt"

python3 findings_gate.py "${1:-check}" baseline.txt "$out"/*.sarif "$out/tidy.txt" "$out/cppcheck.txt"
