#!/bin/bash
# Chapter 5 of Volume 2: a Yocto layer with one recipe, from `bitbake-layers create-layer`
# to the variables that BitBake resolves for the recipe. Run it as a normal user, not root.
# Usage: examples/yocto/workflow.sh /path/to/poky
set -eu
here=$(cd "$(dirname "$0")" && pwd)
poky=$(cd "${1:?usage: workflow.sh /path/to/poky}" && pwd)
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

echo "# bitbake-layers create-layer ../meta-sensorfw"
bitbake-layers create-layer ../meta-sensorfw 2>&1 | grep -E '^(NOTE: Add|Add your new layer)'
echo "# find meta-sensorfw -type f"
(cd .. && find meta-sensorfw -type f | sort)

echo "# bitbake-layers add-layer ../meta-sensorfw"
bitbake-layers add-layer ../meta-sensorfw 2>&1 | grep -E 'Parsing|layer' || true
mkdir -p ../meta-sensorfw/recipes-gpio/gpio-line
cp "$here/recipes-gpio/gpio-line/gpio-line_1.0.bb" ../meta-sensorfw/recipes-gpio/gpio-line/
echo "# bitbake -p  (recipe added, source file not copied yet)"
bitbake -p 2>&1 | sed -e "s#$work/meta-sensorfw/recipes-gpio/gpio-line/#.../#g" \
    -e 's#Parsing recipes...##' -e 's#: file could not be found#:\n  file could not be found#' |
    grep -A5 'Unable to get checksum' | cut -c1-100 || true
cp -r "$here/recipes-gpio/gpio-line/files" ../meta-sensorfw/recipes-gpio/gpio-line/
echo "# bitbake -p  (after copying files/gpio_line.c)"
bitbake -p 2>&1 | grep -E 'ERROR|Summary' || echo "no errors"
echo "# bitbake-layers show-layers"
bitbake-layers show-layers 2>&1 | grep -E '^(layer|core|yocto|meta-sensorfw)' |
    sed -e "s#$work#.#" -e "s#$poky#poky#" |
    awk '{printf "%-16s %-22s %s\n", $1, $2, $3}'

echo "# bitbake-layers show-recipes gpio-line"
bitbake-layers show-recipes gpio-line 2>&1 | grep -A1 -E '^gpio-line' | sed "s#$work#.#"

echo "# bitbake -e gpio-line | grep -E '^(PN|PV|SRC_URI|S|D|bindir|TARGET_ARCH|MACHINE)='"
bitbake -e gpio-line 2>&1 |
    grep -E '^(export )?(PN|PV|SRC_URI|S|D|bindir|TARGET_ARCH|MACHINE)=' |
    sed -e "s#$work#.#g" -e "s#$poky#poky#g" -e 's/^export //' | cut -c1-100
echo "# bitbake gpio-line -c listtasks"
bitbake gpio-line -c listtasks 2>&1 | grep -E '^do_(fetch|unpack|patch|configure|compile|install|package|build) ' | cut -c1-100
