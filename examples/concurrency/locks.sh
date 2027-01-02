#!/bin/sh
# Chapter 1 of Volume 2: the types of mutex, a timed lock that breaks a deadlock, and the
# three protocols of a mutex under SCHED_FIFO. inversion needs the right to set real-time
# priorities.
set -eu
cd "$(dirname "$0")/src"
out=${OUT:-/tmp/locks_build}
mkdir -p "$out"
gcc -O1 -Wall -Wextra mutex_kinds.c -o "$out/mutex_kinds" -pthread
gcc -O1 -Wall -Wextra inversion.c -o "$out/inversion" -pthread
"$out/mutex_kinds"
# The pause keeps the three runs out of one period of the real-time throttle of Linux, which
# stops real-time threads that use more than 95 percent of a second.
for protocol in none inherit protect; do
    "$out/inversion" "$protocol"
    sleep 1.2
done
