#!/bin/bash
# Builds an x86-64 Ubuntu guest with a kernel that has ftrace, and trace-cmd, to run the commands of the
# section on trace-cmd in Chapter 13 of Volume 2. The arm64 image of trace/ has no trace-cmd.
# Needs root, debootstrap, mke2fs and the Ubuntu archive. Usage: sudo examples/linux/tracecmd-guest.sh <directory>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
dir=${1:?usage: tracecmd-guest.sh <directory>}
tree=$dir/tree
mkdir -p "$dir"
if [ ! -d "$tree/etc" ]; then
    debootstrap --variant=minbase --include=procps,less,kmod,trace-cmd \
        noble "$tree" http://archive.ubuntu.com/ubuntu
fi
for d in proc sys dev; do mount --bind /$d "$tree/$d"; done
unmount() { for d in dev sys proc; do mountpoint -q "$tree/$d" && umount "$tree/$d"; done; return 0; }
trap unmount EXIT
chroot "$tree" env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends linux-image-virtual initramfs-tools

cp "$here/trace-cmd/guest-run.sh" "$tree/guest-run.sh"
chmod +x "$tree/guest-run.sh"
echo tracecmd > "$tree/etc/hostname"

cp --dereference "$tree/boot/vmlinuz" "$dir/vmlinuz"
cp --dereference "$tree/boot/initrd.img" "$dir/initrd.img"
unmount
rm -f "$dir/guest.ext4"
mke2fs -q -t ext4 -L guest -d "$tree" "$dir/guest.ext4" 900M
ls -l "$dir"/vmlinuz "$dir"/initrd.img "$dir"/guest.ext4
