#!/bin/bash
# Builds the secure and the non-secure image of the TrustZone example and runs both in QEMU on the machine
# mps2-an505. Usage: examples/security/tz.sh [1|2]
# TEST=1 writes to a read only block, which the non-secure MPU stops. TEST=2 reads secure RAM from the
# non-secure state, which the SAU stops. Run it from the root of the repository.
set -eu
test=${1:-1}
here=examples/security
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
common=(-mcpu=cortex-m33 -mthumb -O1 -Wall -Wextra -Iplatform/include -fno-tree-loop-distribute-patterns
        -ffunction-sections -fdata-sections --specs=nano.specs -nostartfiles "-Wl,--gc-sections")
arm-none-eabi-gcc "${common[@]}" -mcmse -T"$here/tz_secure.ld" -Wl,--section-start=.gnu.sgstubs=0x1003F000 \
    -Wl,--cmse-implib -Wl,--out-implib="$work/veneers.o" \
    "$here/startup_tz.c" platform/arm-m4/platform_semihost.c "$here/tz_secure.c" "$here/secure_entry.c" -o "$work/secure.elf"
arm-none-eabi-gcc "${common[@]}" -DTEST="$test" -T"$here/tz_ns.ld" \
    "$here/startup_tz.c" platform/arm-m4/platform_semihost.c "$here/tz_nonsecure.c" "$work/veneers.o" -o "$work/ns.elf"
status=0
qemu-system-arm -machine mps2-an505 -nographic -semihosting-config enable=on,target=native \
    -kernel "$work/secure.elf" -device loader,file="$work/ns.elf" || status=$?
echo "exit status $status"
