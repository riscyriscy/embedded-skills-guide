#!/bin/bash
# Porting sensorfw from its Makefile to its CMake files: the inventory of the Makefile build (step 1), the comparison
# of the two Cortex-M4 builds (step 4) and a flag that the two tools treat differently. The builds go to
# build/make-m4 and build/m4-release of the repository.
cd "$(dirname "$0")/../../.." || exit 1
rm -rf build/make-m4 build/m4-release
make PLATFORM=m4 > /dev/null || exit 1
cmake --preset m4-release > /dev/null && cmake --build --preset m4-release > /dev/null || exit 1

echo '== Step 1: what the Makefile builds'
echo '$ make -B -n V=1 PLATFORM=m4 | grep -c " -c "'
make -B -n V=1 PLATFORM=m4 | grep -c ' -c '
echo '$ make -B -n V=1 PLATFORM=m4 | grep -c " -o build/make-m4/[a-z_]*$"'
make -B -n V=1 PLATFORM=m4 | grep -c ' -o build/make-m4/[a-z_]*$'
echo '$ make -B -n V=1 PLATFORM=m4 | grep -o "[^ ]*\.a " | sort -u'
make -B -n V=1 PLATFORM=m4 | grep -o '[^ ]*\.a ' | sort -u

echo
echo '== Step 4: the comparison'
cd build || exit 1
echo '$ cd build'
echo '$ arm-none-eabi-size make-m4/sensor_demo make-m4/test_sensor'
arm-none-eabi-size make-m4/sensor_demo make-m4/test_sensor
echo '$ arm-none-eabi-size m4-release/app/sensor_demo m4-release/test/test_sensor'
arm-none-eabi-size m4-release/app/sensor_demo m4-release/test/test_sensor
for t in sensor_demo:app test_sensor:test; do
    n=${t%%:*}; d=${t##*:}
    echo "\$ cmp make-m4/$n m4-release/$d/$n"
    cmp make-m4/$n m4-release/$d/$n && echo '(no output: identical)'
done
echo '$ diff <(arm-none-eabi-nm -n make-m4/test_sensor) <(arm-none-eabi-nm -n m4-release/test/test_sensor)'
diff <(arm-none-eabi-nm -n make-m4/test_sensor | cut -c1-80) <(arm-none-eabi-nm -n m4-release/test/test_sensor | cut -c1-80)
cd ..
echo '$ make -B -n V=1 PLATFORM=m4 | grep -- "-o build/make-m4/test_sensor$" | grep -o "[^ ]*\.a"'
make -B -n V=1 PLATFORM=m4 | grep -- '-o build/make-m4/test_sensor$' | grep -o '[^ ]*\.a'
echo '$ ninja -C build/m4-release -t commands test_sensor | tail -n 1 | grep -o "[^ ]*\.a"'
ninja -C build/m4-release -t commands test_sensor | tail -n 1 | grep -o '[^ ]*\.a'
echo '# options that only one of the two compile lines of lib/src/ringbuf.c holds'
python3 - <<'PY'
import json, os, shlex, subprocess
make = subprocess.run(["make", "-B", "-n", "V=1", "PLATFORM=m4"], capture_output=True, text=True).stdout.splitlines()
make_line = next(l for l in make if " -c lib/src/ringbuf.c " in l)
cc = json.load(open("build/m4-release/compile_commands.json"))
cmake_line = next(e["command"] for e in cc if e["file"].endswith("lib/src/ringbuf.c"))
def opts(line):
    out, skip = set(), False
    for t in shlex.split(line)[1:]:
        if skip: skip = False; continue
        if t in ("-o", "-c"): skip = True; continue
        if t.endswith("ringbuf.c") or t.startswith(("-MMD", "-MP")): continue
        out.add(t.replace(os.getcwd() + "/", ""))
    return out
m, c = opts(make_line), opts(cmake_line)
for t in sorted(m - c): print("only in make:  ", t)
for t in sorted(c - m): print("only in cmake: ", t)
PY

echo
echo '== A flag in the style of the Makefile'
echo '$ make PLATFORM=m4 EXTRA_CFLAGS=-DEXTRA_CHECKS=1 | grep -c " CC "'
make PLATFORM=m4 EXTRA_CFLAGS=-DEXTRA_CHECKS=1 | grep -c ' CC '
rm -rf build/m4-release
echo '$ cmake --preset m4-release -DCMAKE_C_FLAGS_RELEASE="-Os -DNDEBUG -DEXTRA_CHECKS=1" > /dev/null'
cmake --preset m4-release -DCMAKE_C_FLAGS_RELEASE="-Os -DNDEBUG -DEXTRA_CHECKS=1" > /dev/null
echo '$ cmake --build --preset m4-release | grep -c "Building C"'
cmake --build --preset m4-release | grep -c 'Building C'
rm -rf build/m4-release
echo '$ cmake --preset m4-release -DCMAKE_C_FLAGS=-DEXTRA_CHECKS=1 > /dev/null'
cmake --preset m4-release -DCMAKE_C_FLAGS=-DEXTRA_CHECKS=1 > /dev/null
echo '$ cmake --build --preset m4-release 2>&1 | grep -m 2 "Error"'
cmake --build --preset m4-release 2>&1 | grep -m 2 'Error' | sed 's|^/tmp/[^:]*:|platform_semihost.s:|'
rm -rf build/m4-release
