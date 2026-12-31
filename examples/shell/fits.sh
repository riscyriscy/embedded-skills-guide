#!/bin/bash
# Reports whether each firmware image fits its slot.
# Usage: fits.sh [-q] [-s <slot_bytes>] <image>...
set -euo pipefail
# shellcheck source=/dev/null
. "$(dirname "$0")/sysexits.sh"

usage="usage: fits.sh [-q] [-s <slot_bytes>] <image>..."
die() {
    echo "fits.sh: $*" >&2
    echo "$usage" >&2
    exit "$EX_USAGE"
}

slot=1048576 quiet=false
while getopts ':hqs:' opt; do
    case $opt in
    h)
        echo "$usage"
        exit "$EX_OK"
        ;;
    q) quiet=true ;;
    s) slot=$OPTARG ;;
    :) die "option -$OPTARG needs a value" ;;
    *) die "unknown option -$OPTARG" ;;
    esac
done
shift $((OPTIND - 1))

[[ $slot =~ ^[1-9][0-9]*$ ]] || die "not a size in bytes: $slot"
[ $# -gt 0 ] || die "no image named"

status=$EX_OK
for image in "$@"; do
    if [ ! -r "$image" ]; then
        echo "fits.sh: cannot read $image" >&2
        status=$EX_NOINPUT
    elif [ "$(wc -c <"$image")" -gt "$slot" ]; then
        echo "fits.sh: $image is over $slot bytes" >&2
        status=1
    elif ! $quiet; then
        echo "$image: fits"
    fi
done
exit "$status"
