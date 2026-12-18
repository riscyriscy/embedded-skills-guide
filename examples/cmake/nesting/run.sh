#!/bin/sh
# Two failures of nested CMake projects: a property read before its target exists, and a misspelled library name.
cd "$(dirname "$0")" || exit 1
B=$(mktemp -d)
echo '== A property of a target that is defined later'
echo '$ cmake -S order -B build/order -G Ninja'
cmake -S order -B $B/order -G Ninja 2>&1 | grep -v '^-- \(The C\|Detecting\|Check for\|Build files\)'
echo
echo '$ cmake -S order -B build/order2 -G Ninja -DLIB_FIRST=ON'
cmake -S order -B $B/order2 -G Ninja -DLIB_FIRST=ON 2>&1 | grep -v '^-- \(The C\|Detecting\|Check for\|Build files\)' | sed "s|$PWD|.|"
echo
echo '== A name that nobody defined: bare, and with a namespace'
echo '$ cmake -S typo -B build/bare -G Ninja -DTARGET_NAME=sensro && cmake --build build/bare'
cmake -S typo -B $B/bare -G Ninja -DTARGET_NAME=sensro 2>&1 | grep -v '^-- \(The C\|Detecting\|Check for\|Build files\)'
cmake --build $B/bare 2>&1 | grep -i 'cannot find\|collect2\|FAILED' | head -4
echo
echo '$ cmake -S typo -B build/ns -G Ninja -DTARGET_NAME=fw::sensro'
cmake -S typo -B $B/ns -G Ninja -DTARGET_NAME=fw::sensro 2>&1 | grep -v '^-- \(The C\|Detecting\|Check for\|Build files\)'
echo
echo '$ cmake -S typo -B build/ok -G Ninja -DTARGET_NAME=fw::sensor && cmake --build build/ok'
cmake -S typo -B $B/ok -G Ninja -DTARGET_NAME=fw::sensor > /dev/null 2>&1 && cmake --build $B/ok 2>&1 | tail -2
rm -rf $B
