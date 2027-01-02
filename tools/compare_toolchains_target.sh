#!/bin/bash
# The target version of compare_toolchains.sh: builds the Cortex-M4 tests and the application with two
# arm-none-eabi toolchains, runs the tests in QEMU, and compares the warnings and the size of the
# application and of a FreeRTOS example. Chapter 12 of Volume 1, the section on a toolchain upgrade.
# Usage: tools/compare_toolchains_target.sh <bin directory of the old toolchain> <bin directory of the new one>
# An empty string means the toolchain that is on the PATH.
set -u
old=${1?old bin directory}; new=${2?new bin directory}
root=$(git rev-parse --show-toplevel) && cd "$root" || exit 1
out=build/toolchains-m4; rm -rf "$out"; mkdir -p "$out"
run() {   # run <label> <bin directory>
    local label=$1 bin=$2 dir=$out/$1
    local P=$PATH; [ -n "$bin" ] && P=$bin:$PATH
    local ver; ver=$(PATH=$P arm-none-eabi-gcc --version | awk 'NR == 1 { print $(NF - 1) }')
    {
        PATH=$P cmake -S examples/testing -B "$dir-tests" -G Ninja --toolchain "$PWD/cmake/arm-none-eabi.cmake" -DCMAKE_BUILD_TYPE=Release &&
        PATH=$P cmake --build "$dir-tests" &&
        PATH=$P cmake --preset m4-release -B "$dir-app" &&
        PATH=$P cmake --build "$dir-app" &&
        PATH=$P cmake --preset m4 -S examples/freertos -B "$dir-rtos" &&
        PATH=$P cmake --build "$dir-rtos"
    } > "$dir.build.log" 2>&1 || { echo "$label: build failed, see $dir.build.log"; return 1; }
    grep -o 'warning: .*' "$dir.build.log" | sort > "$dir.warnings"
    local tests; tests=$(cd "$dir-tests" && PATH=$P ctest 2>&1 | grep 'tests passed' | sed 's/^ *//')
    local elf; elf=$(find "$dir-app" -name sensor_demo -type f | head -1)
    local sz; sz=$(PATH=$P arm-none-eabi-size "$elf" | awk 'NR == 2 { printf "text %d data %d bss %d", $1, $2, $3 }')
    local rtos; rtos=$(PATH=$P arm-none-eabi-size "$dir-rtos/tasks" | awk 'NR == 2 { printf "text %d data %d bss %d", $1, $2, $3 }')
    printf '%-4s GCC %s: %s, %s warnings\n' "$label" "$ver" "$tests" "$(wc -l < "$dir.warnings")"
    printf '     sensor_demo %s\n     tasks       %s\n' "$sz" "$rtos"
}
run old "$old"; run new "$new"
echo "warnings only in the new toolchain:"; comm -13 "$out/old.warnings" "$out/new.warnings" | sed 's/^/  /'
echo "warnings only in the old toolchain:"; comm -23 "$out/old.warnings" "$out/new.warnings" | sed 's/^/  /'
