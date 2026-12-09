#!/bin/bash
# Times a clean build of BusyBox three ways: without ccache, with an empty cache, and with a warm cache after
# make clean. It then compares the executables. Chapter 8 of Volume 2. BusyBox is configured by build.sh.
# Usage: BUSYBOX_SRC=... examples/linux/ccache.sh
set -eu
: "${BUSYBOX_SRC:?set BUSYBOX_SRC to a configured BusyBox source tree}"
CCACHE_DIR=$(mktemp -d)
export CCACHE_DIR
# BusyBox writes the time of the configuration into include/autoconf.h, so every build would differ from the last.
export KCONFIG_NOTIMESTAMP=1
trap 'rm -rf "$CCACHE_DIR"' EXIT
cross=aarch64-linux-gnu-
jobs=${JOBS:-2}
build() {   # build <label> [CC override]
    make -C "$BUSYBOX_SRC" CROSS_COMPILE=$cross clean > /dev/null
    s=$(date +%s.%N)
    make -C "$BUSYBOX_SRC" CROSS_COMPILE=$cross -j"$jobs" busybox "${@:2}" > /dev/null 2>&1
    e=$(date +%s.%N)
    printf '%-24s %6.1f s\n' "$1" "$(echo "$e - $s" | bc)"
    sha256sum "$BUSYBOX_SRC/busybox" | cut -c1-16
}
stats() { ccache -s | grep -E 'Hits:|Misses:' | sed 's/^ *//' | head -2; }
build "without ccache"
build "ccache, empty cache" CC="ccache ${cross}gcc"
stats
ccache -z > /dev/null
build "ccache, warm cache" CC="ccache ${cross}gcc"
stats
