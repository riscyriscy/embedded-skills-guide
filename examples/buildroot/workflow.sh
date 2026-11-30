#!/bin/sh
# Chapter 5 of Volume 2: the Buildroot configuration workflow, end to end, with the external
# tree in ./external. Usage: examples/buildroot/workflow.sh /path/to/buildroot
# The package gpio-line is built as a host package, so that every stage of a package build
# (sync, configure, build, install) runs without a cross toolchain download.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
br=$(cd "${1:?usage: workflow.sh /path/to/buildroot}" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
ext="$here/external"
clean() { sed -e "s#$out#out#g" -e "s#$here#examples/buildroot#g" -e 's/\x1b\[[0-9;]*m//g'; }

echo "# make O=out BR2_EXTERNAL=external sensorfw_defconfig"
make -C "$br" O="$out" BR2_EXTERNAL="$ext" sensorfw_defconfig 2>&1 |
    grep -E 'configuration written' | clean
echo "# wc -l sensorfw_defconfig out/.config"
(cd "$ext/configs" && wc -l sensorfw_defconfig)
(cd "$out" && wc -l .config | sed 's#\.config#out/.config#')

echo "# utils/config --set-str BR2_TARGET_GENERIC_HOSTNAME logger"
"$br/utils/config" --file "$out/.config" --set-str BR2_TARGET_GENERIC_HOSTNAME logger
make -C "$out" olddefconfig >/dev/null 2>&1
echo "# make savedefconfig BR2_DEFCONFIG=out/new_defconfig; diff old new"
make -C "$out" savedefconfig BR2_DEFCONFIG="$out/new_defconfig" >/dev/null 2>&1
diff "$ext/configs/sensorfw_defconfig" "$out/new_defconfig" || true

echo "# make gpio-line-show-depends gpio-line-show-version"
make -s -C "$out" gpio-line-show-depends gpio-line-show-version

echo "# make host-gpio-line"
make -C "$out" host-gpio-line 2>&1 | clean |
    grep -E '^>>> host-gpio-line|^/usr/bin/(gcc|install)' |
    sed -e 's# -I[^ ]*##' -e 's# -L[^ ]*##' -e 's# -Wl,-rpath,[^ ]*##' \
        -e 's#out/build/host-gpio-line-custom#build#g' | cut -c1-100
echo "# ls out/host/bin"
ls "$out/host/bin"
