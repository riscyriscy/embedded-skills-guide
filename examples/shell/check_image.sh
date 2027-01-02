#!/bin/bash
# Checks that a firmware image exists, is not empty and fits its slot.
# Usage: check_image.sh <image> <slot_bytes>
set -euo pipefail
# shellcheck source=/dev/null
. "$(dirname "$0")/sysexits.sh"

die() {
    local status=$1
    shift
    echo "check_image.sh: $*" >&2
    exit "$status"
}

[ $# -eq 2 ] || die "$EX_USAGE" "usage: check_image.sh <image> <slot_bytes>"
image=$1 slot=$2
[[ $slot =~ ^[1-9][0-9]*$ ]] || die "$EX_USAGE" "not a size in bytes: $slot"
[ -r "$image" ] || die "$EX_NOINPUT" "cannot read $image"

size=$(wc -c <"$image")
[ "$size" -gt 0 ] || die "$EX_DATAERR" "$image is empty"
[ "$size" -le "$slot" ] || die 1 "$image is $size bytes, the slot holds $slot"
echo "$image: $size of $slot bytes"
