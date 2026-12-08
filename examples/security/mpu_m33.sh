#!/bin/bash
# Builds mpu_m33.c for the Cortex-M33 and runs it in QEMU. Usage: examples/security/mpu_m33.sh [1|2]
# TEST=1 writes to the read only block and TEST=2 calls code in the RAM. Run it from the root of the repository.
set -eu
test=${1:-1}
here=examples/security
elf=$(mktemp --suffix=.elf); trap 'rm -f "$elf"' EXIT
arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -O1 -Wall -Wextra -DTEST="$test" -Iplatform/include \
    -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections \
    --specs=nano.specs -nostartfiles -Wl,--gc-sections -T"$here/mpu_m33.ld" \
    "$here/startup_mpu.c" platform/arm-m4/platform_semihost.c "$here/mpu_m33.c" -o "$elf"
status=0
qemu-system-arm -machine mps2-an505 -nographic -semihosting-config enable=on,target=native -kernel "$elf" || status=$?
echo "exit status $status"
