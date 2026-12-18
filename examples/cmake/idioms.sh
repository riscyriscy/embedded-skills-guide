#!/bin/bash
# The same one-file change under both build systems, with the commands printed, then a changed flag and the files that
# record header dependencies. Host builds, so no cross compiler is needed.
cd "$(dirname "$0")/../.." || exit 1
rm -rf build/make-host build/host
make > /dev/null || exit 1
cmake --preset host > /dev/null && cmake --build --preset host > /dev/null || exit 1
touch lib/src/stats.c
echo '$ make V=1 | grep -v "^echo "'
make V=1 | grep -v "^echo " | cut -c1-100
echo
echo '$ cmake --build --preset host -v'
cmake --build --preset host -v | sed "s|$PWD/||g" | cut -c1-100

echo
echo '== A changed flag'
echo '$ make EXTRA_CFLAGS=-DEXTRA_CHECKS=1 | grep -c " CC "'
make EXTRA_CFLAGS=-DEXTRA_CHECKS=1 | grep -c ' CC '
echo '$ cmake --preset host -DCMAKE_C_FLAGS=-DEXTRA_CHECKS=1 > /dev/null'
cmake --preset host -DCMAKE_C_FLAGS=-DEXTRA_CHECKS=1 > /dev/null
echo '$ cmake --build --preset host | grep -c "Building C"'
cmake --build --preset host | grep -c 'Building C'

echo
echo '== Clean and dependency files'
echo '$ ninja -C build/host -t commands lib/libsensor.a | sed -n 2p | grep -o -- "-MD -MT [^ ]* -MF [^ ]*"'
ninja -C build/host -t commands lib/libsensor.a | sed -n 2p | grep -o -- '-MD -MT [^ ]* -MF [^ ]*'
echo '$ cmake --build --preset host --target clean | tail -n 1'
cmake --build --preset host --target clean | tail -n 1
