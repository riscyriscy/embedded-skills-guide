#!/bin/bash
# Chapter 16 of Volume 2: puts the recipe of the kernel module into a new layer and lets BitBake parse it.
# It prints the variables that BitBake resolves and builds nothing. Run it as a normal user, not root.
# Usage: examples/yocto/module.sh /path/to/poky
set -eu
here=$(cd "$(dirname "$0")" && pwd)
poky=$(cd "${1:?usage: module.sh /path/to/poky}" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export LANG=C.UTF-8 LC_ALL=C.UTF-8
cd "$work"
set +u   # oe-init-build-env reads variables that may be unset
# shellcheck disable=SC1091
. "$poky/oe-init-build-env" build > /dev/null
set -u
{
    echo 'MACHINE = "qemuarm64"'
    echo 'BB_NO_NETWORK = "1"'
} >> conf/local.conf

bitbake-layers create-layer ../meta-sensorfw > /dev/null
bitbake-layers add-layer ../meta-sensorfw > /dev/null
recipe=../meta-sensorfw/recipes-kernel/sfw-counter
mkdir -p "$recipe/files"
cp "$here/recipes-kernel/sfw-counter/sfw-counter_1.0.bb" "$recipe/"
cp "$here/../linux/module/Makefile" "$here/../linux/module/sfw_counter.c" "$recipe/files/"

echo "# bitbake -p"
bitbake -p 2>&1 | grep -E 'ERROR|Summary' || echo "no errors"
echo "# bitbake -e sfw-counter | grep -E '^(PN|PV|SRC_URI|KERNEL_MODULE_[A-Z]+|module_conf_sfw_counter)='"
bitbake -e sfw-counter 2>&1 |
    grep -E '^(export )?(PN|PV|SRC_URI|KERNEL_MODULE_[A-Z]+|module_conf_sfw_counter)=' |
    sed -e 's/^export //' | cut -c1-100
echo "# bitbake sfw-counter -c listtasks"
bitbake sfw-counter -c listtasks 2>&1 | grep -E '^do_(fetch|unpack|configure|compile|install|package) ' | cut -c1-100
