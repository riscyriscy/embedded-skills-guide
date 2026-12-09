#!/bin/bash
# The stack depth of the task of demos/stackdepth.c, computed from the call graph and measured in QEMU
# (Chapter 18 of Volume 1). Needs the Arm toolchain, CMake, Ninja and qemu-system-arm; run it from the root of the repository.
set -eu
rm -rf build/ci
CFLAGS=-fcallgraph-info=su cmake --preset m4 -S examples/freertos -B build/ci > /dev/null
cmake --build build/ci --target stackdepth > /dev/null
mapfile -t ci < <(find build/ci -name '*.ci' -not -path '*CompilerId*')
echo "\$ tools/stack_depth.py worker_task \$(find build/ci -name '*.ci' -not -path '*CompilerId*')"
tools/stack_depth.py worker_task "${ci[@]}" || true
echo "\$ tools/stack_depth.py --cut rt_assert_failed --extra 64 worker_task \$(find build/ci -name '*.ci' -not -path '*CompilerId*')"
tools/stack_depth.py --cut rt_assert_failed --extra 64 worker_task "${ci[@]}"
echo '$ qemu-system-arm ... -kernel build/ci/stackdepth'
qemu-system-arm -machine mps2-an386 -nographic -icount shift=5,sleep=off -semihosting-config enable=on,target=native -kernel build/ci/stackdepth
