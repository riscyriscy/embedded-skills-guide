#!/bin/bash
# Builds the FreeRTOS examples in two different directories with one ccache, and compares the hits and the
# executables. The toolchain file maps the build directory to "." with -ffile-prefix-map, so the second
# build does not depend on where the first one ran. Chapter 8 of Volume 2. Run it from the root of the repository.
set -eu
CCACHE_DIR=$(mktemp -d)
export CCACHE_DIR
trap 'rm -rf "$CCACHE_DIR"' EXIT
rm -rf build/cc-a build/cc-b
for dir in cc-a cc-b; do
    cmake --preset m4 -S examples/freertos -B "build/$dir" -DCMAKE_C_COMPILER_LAUNCHER=ccache > /dev/null
    ccache -z > /dev/null
    cmake --build "build/$dir" > /dev/null
    echo "build/$dir: $(ccache -s | grep -E 'Hits:' | head -1 | sed 's/^ *//')"
done
sha256sum build/cc-a/tasks build/cc-b/tasks | cut -c1-16,65-
