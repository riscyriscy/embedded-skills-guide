#!/bin/bash
# Builds rtt_demo.c for the Cortex-M4 and reads its RTT style channel through the gdb stub of QEMU.
# Usage: examples/debug/rtt.sh   Run it from the root of the repository.
set -eu
here=examples/debug
elf=$(mktemp --suffix=.elf); trap 'rm -f "$elf"; kill ${qemu:-0} 2>/dev/null || true' EXIT
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -O1 -g -Wall -Wextra -Iplatform/include \
    -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections --specs=nano.specs -nostartfiles \
    -Wl,--gc-sections -Tplatform/arm-m4/link.ld platform/arm-m4/startup.c platform/arm-m4/platform_semihost.c \
    "$here/rtt_lite.c" "$here/rtt_demo.c" -o "$elf"
qemu-system-arm -machine mps2-an386 -nographic -semihosting-config enable=on,target=native -S -gdb tcp::1234 \
    -kernel "$elf" < /dev/null > /dev/null 2>&1 &
qemu=$!
sleep 1
gdb-multiarch -q -batch -ex "file $elf" -x "$here/rtt.gdb" 2>&1 | grep -v "^warning\|^Reading\|^\[Inferior"
