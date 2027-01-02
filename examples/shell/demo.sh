#!/bin/bash
# Calls check_image.sh in five ways and acts on each exit status.
here=$(cd "$(dirname "$0")" && pwd)
# shellcheck source=/dev/null
. "$here/sysexits.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work" || exit "$EX_CANTCREAT"
head -c 1000 /dev/zero >app.bin
: >empty.bin

try() {
    local status=0
    echo "\$ check_image.sh $*"
    "$here/check_image.sh" "$@" || status=$?
    case $status in
    "$EX_OK") echo "status $status: flash it" ;;
    1) echo "status $status: the check failed, shrink the image" ;;
    "$EX_USAGE") echo "status $status: fix the call" ;;
    "$EX_DATAERR" | "$EX_NOINPUT") echo "status $status: build the image again" ;;
    *) echo "status $status: not expected" ;;
    esac
}

try app.bin 2048
try app.bin 512
try app.bin
try empty.bin 2048
try missing.bin 2048
