#!/bin/bash
# Builds sensorfw with Meson for the host and for the Cortex-M4, runs the tests and compares sizes with CMake.
set -u
cd "$(dirname "$0")" || exit 1
rm -rf build build-m4
echo '== Host build'
CC=cc meson setup build 2>&1 | grep -E 'Project name|Project version|C compiler|Build targets'
meson compile -C build 2>&1 | tail -3
meson test -C build 2>&1 | grep -E ' OK |FAIL|^Ok:|^Fail:'
echo
echo '== Cortex-M4 build'
meson setup build-m4 --cross-file arm-none-eabi.ini -Dbuildtype=minsize -Db_ndebug=true 2>&1 | grep -E 'C compiler for the host|Host machine cpu |Build targets'
meson compile -C build-m4 2>&1 | tail -2
meson test -C build-m4 2>&1 | grep -E ' OK |FAIL|^Ok:|^Fail:'
echo
echo '== Sizes of the Meson and the CMake image'
(cd ../.. && cmake --preset m4-release >/dev/null && cmake --build build/m4-release >/dev/null)
arm-none-eabi-size build-m4/sensor_demo build-m4/test_sensor ../../build/m4-release/app/sensor_demo ../../build/m4-release/test/test_sensor | sed 's#../../build/m4-release/#cmake: #; s#build-m4/#meson: #'
echo
echo '== Files'
wc -l meson.build arm-none-eabi.ini
