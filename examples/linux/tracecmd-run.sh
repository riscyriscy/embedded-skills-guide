#!/bin/bash
# Runs the guest of tracecmd-guest.sh in QEMU with software emulation. The script guest-run.sh is the init program of
# the guest: it runs the trace-cmd sessions and powers the machine off. Usage: examples/linux/tracecmd-run.sh <directory>
set -eu
dir=${1:?usage: tracecmd-run.sh <directory>}
timeout -s KILL "${TIMEOUT:-600}" qemu-system-x86_64 -machine q35 -cpu max -m 1024 -smp 2 -nographic -no-reboot -net none \
    -kernel "$dir/vmlinuz" -initrd "$dir/initrd.img" -drive file="$dir/guest.ext4",format=raw,if=virtio,snapshot=on \
    -append "console=ttyS0 root=/dev/vda rw quiet loglevel=3 init=/guest-run.sh" < /dev/null 2>&1 | tr -d '\r' | sed -e 's/\x1bc//' -e 's/\x1b\[[0-9;?]*[a-zA-Z]//g'
