#!/bin/bash
# Builds the host tests with an old and a new compiler in separate directories and compares the results:
# the warnings, the tests and the size of the test programs. Chapter 12 of Volume 1, the section on a
# toolchain upgrade. Usage: tools/compare_toolchains.sh <old C compiler> <new C compiler>
# For a target, use the same steps with a toolchain file for each version (cmake/arm-none-eabi.cmake).
set -u
old=${1:?old compiler, for example gcc-13}; new=${2:?new compiler, for example gcc-14}
root=$(git rev-parse --show-toplevel) && cd "$root" || exit 1
out=build/toolchains; rm -rf "$out"; mkdir -p "$out"
run() {   # run <compiler>
    local cc=$1 dir=$out/$1
    cmake -S examples/testing -B "$dir" -G Ninja -DCMAKE_C_COMPILER="$cc" -DCMAKE_BUILD_TYPE=Release > "$dir.configure.log" 2>&1 || { echo "$cc: configure failed"; return 1; }
    cmake --build "$dir" > "$dir.build.log" 2>&1
    grep -o 'warning: .*' "$dir.build.log" | sort > "$dir.warnings"
    local tests; tests=$(cd "$dir" && ctest 2>&1 | grep 'tests passed')
    local programs; mapfile -t programs < <(find "$dir" -maxdepth 1 -type f -perm -u+x -name 'test_*')
    local text; text=$(size "${programs[@]}" | awk 'NR > 1 { sum += $1 } END { print sum }')
    tests=${tests#"${tests%%[! ]*}"}   # without the leading spaces
    printf '%-7s %s, %s warnings, %s bytes of code in the test programs\n' "$cc" "$tests" "$(wc -l < "$dir.warnings")" "$text"
}
run "$old"; run "$new"
echo "warnings only in $new:"
comm -13 "$out/$old.warnings" "$out/$new.warnings" | sed 's/^/  /'
echo "warnings only in $old:"
comm -23 "$out/$old.warnings" "$out/$new.warnings" | sed 's/^/  /'
