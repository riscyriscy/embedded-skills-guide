#!/bin/sh
# Boots a kernel image with a device tree blob of this directory and an initramfs that holds
# BusyBox and the file "init" of this directory. QEMU gets the blob with -dtb, so the kernel
# reads this tree and not the one that QEMU generates.
# Usage: examples/linux/dt/run.sh Image board.dtb busybox
set -eu
here=$(cd "$(dirname "$0")" && pwd)
image=${1:?usage: run.sh Image board.dtb busybox}
dtb=${2:?usage: run.sh Image board.dtb busybox}
busybox=${3:?usage: run.sh Image board.dtb busybox}
work=$(mktemp -d)
mkdir -p "$work/fs/bin" "$work/fs/proc" "$work/fs/sys" "$work/fs/dev"
cp "$busybox" "$work/fs/bin/busybox"
for applet in sh mount ls cat grep cut sed tr dmesg echo poweroff; do
    ln -s busybox "$work/fs/bin/$applet"
done
cp "$here/init" "$work/fs/init"
(cd "$work/fs" && find . | cpio -o -H newc --quiet | gzip -9 > "$work/initramfs.cpio.gz")
timeout 60 qemu-system-aarch64 -machine virt -cpu cortex-a57 -m 128 -smp 1 -nographic \
    -no-reboot -dtb "$dtb" -kernel "$image" -initrd "$work/initramfs.cpio.gz" \
    -append "console=ttyAMA0 rdinit=/init quiet" 2>&1 | tr -d '\r' | grep -a -v 'reboot: Power down'
rm -rf "$work"
