#!/bin/bash
# Builds the programs of the runs of Chapter 13 of Volume 2 for arm64, all static: perf, cyclictest and the two
# versions of examples/size/hot.c. The sources of zlib, elfutils, rt-tests, numactl and the kernel (perf is part of
# the kernel tree, and its version should be that of the kernel that runs it) are not part of the project.
# perf needs libelf to turn an address into a function name; without it perf report prints raw addresses.
# Usage: LINUX_SRC=... ZLIB_SRC=... ELFUTILS_SRC=... RT_TESTS_SRC=... NUMA_SRC=... examples/linux/trace/tools.sh [output directory]
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${1:-$root/build/linux-trace}
: "${LINUX_SRC:?set LINUX_SRC to the kernel source tree}"
: "${ZLIB_SRC:?set ZLIB_SRC to the zlib source}"
: "${ELFUTILS_SRC:?set ELFUTILS_SRC to the elfutils source}"
: "${RT_TESTS_SRC:?set RT_TESTS_SRC to the rt-tests source}"
: "${NUMA_SRC:?set NUMA_SRC to the numactl source}"
cross=aarch64-linux-gnu-
jobs=${JOBS:-2}
mkdir -p "$out"
out=$(cd "$out" && pwd)
sysroot=$out/sysroot
mkdir -p "$sysroot/include" "$sysroot/lib"

# zlib and libelf, static, in a private sysroot
(cd "$ZLIB_SRC" && CC=${cross}gcc ./configure --prefix="$sysroot" --static && make -j"$jobs" && make install)
(cd "$ELFUTILS_SRC" && CFLAGS="-O2 -I$sysroot/include" LDFLAGS="-L$sysroot/lib" ./configure --host=aarch64-linux-gnu \
    --enable-static --disable-shared --disable-debuginfod --disable-libdebuginfod --disable-nls --without-bzlib \
    --without-lzma --without-zstd --disable-demangler \
    && make -C lib -j"$jobs" && make -C libelf -j"$jobs" \
    && cp libelf/libelf.h libelf/gelf.h libelf/elf-knowledge.h version.h "$sysroot/include/" && cp libelf/libelf.a "$sysroot/lib/")

# perf, with the software events and libelf and nothing else that needs a library
rm -rf "$out/perf-build" && mkdir -p "$out/perf-build"
make -C "$LINUX_SRC/tools/perf" -j"$jobs" O="$out/perf-build" ARCH=arm64 CROSS_COMPILE=$cross \
    EXTRA_CFLAGS="-I$sysroot/include" LDFLAGS="-static -L$sysroot/lib" \
    NO_LIBPYTHON=1 NO_LIBPERL=1 NO_GTK2=1 NO_SLANG=1 NO_LIBTRACEEVENT=1 NO_LIBBPF=1 NO_DEMANGLE=1 NO_LIBNUMA=1 \
    NO_LIBCRYPTO=1 NO_LIBUNWIND=1 NO_SDT=1 NO_JVMTI=1 NO_BACKTRACE=1 NO_LIBDW=1 NO_DWARF=1 NO_LIBCAP=1 NO_LZMA=1 \
    NO_ZSTD=1 NO_AUXTRACE=1 NO_LIBAUDIT=1 NO_LIBBABELTRACE=1
cp "$out/perf-build/perf" "$out/perf"

# cyclictest, with libnuma built from its own source
(cd "$NUMA_SRC" && autoreconf -fi && ./configure --host=aarch64-linux-gnu --enable-static --disable-shared \
    && make -j"$jobs" libnuma.la)
make -C "$RT_TESTS_SRC" clean
make -C "$RT_TESTS_SRC" -j"$jobs" CC=${cross}gcc cyclictest CFLAGS="-O2 -Wall -Wno-nonnull -Wno-error -I$NUMA_SRC" \
    LDFLAGS="-static -L$NUMA_SRC/.libs"
cp "$RT_TESTS_SRC/cyclictest" "$out/cyclictest"

# the program to profile, with debug information so that perf can name the functions
for v in "" "-DFAST"; do
    n=hot; [ -n "$v" ] && n=hot_fast
    ${cross}gcc -O2 -g -static $v -DRINGBUF_CAPACITY=64u -I"$root/lib/include" "$root/examples/size/hot.c" \
        "$root/lib/src/ringbuf.c" "$root/lib/src/stats.c" -o "$out/$n"
done
ls -l "$out/perf" "$out/cyclictest" "$out/hot" "$out/hot_fast"
