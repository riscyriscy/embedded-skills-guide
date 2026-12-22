#!/bin/sh
# Builds and runs the design models of the chapter and writes what they print to the out directory.
# Usage: design/run.sh [outdir]      (run from the repository root; needs gcc, python3)
set -e
OUT=${1:-out}
BUILD=${BUILD:-build}
mkdir -p "$OUT" "$BUILD"
CFLAGS="-std=c99 -Wall -Wextra -Wshadow -Wconversion -O1"
for p in node_fsm dma_timing ownership; do
    gcc $CFLAGS -o "$BUILD/$p" "design/$p.c"
done
gcc $CFLAGS -DDEMO_GAP -o "$BUILD/node_fsm_gap" design/node_fsm.c
for m in matrix edges ignored day ops bad verybad; do
    "$BUILD/node_fsm" $m > "$OUT/$m.txt"
done
"$BUILD/node_fsm_gap" matrix > "$OUT/gap.txt" 2>&1 || true
"$BUILD/dma_timing" 2 40 25 > "$OUT/dma2.txt" || true
"$BUILD/dma_timing" 4 40 25 > "$OUT/dma4.txt"
"$BUILD/dma_timing" 4 80 25 > "$OUT/dma4_80.txt" || true
{ "$BUILD/dma_timing" 2 sweep || true; "$BUILD/dma_timing" 3 sweep || true; "$BUILD/dma_timing" 4 sweep; } > "$OUT/sweep.txt"
for m in normal outage bug; do
    "$BUILD/ownership" $m > "$OUT/own_$m.txt" || true
done
python3 tools/budget.py design/budget.csv --flash 114688 --ram 65536 > "$OUT/budget.txt"
python3 tools/rta.py sampler:20:0.2 supervisor:100:0.3 link_rx:100:0.4 link_tx:100:0.5 \
    process:100:1.5 heater:1000:0.8 storage:1000:2 > "$OUT/rta.txt"
python3 tools/trace.py design/requirements.csv design > "$OUT/trace.txt" || true
echo "outputs written to $OUT"
python3 tools/cells.py "$OUT/matrix.txt" "$OUT/day.txt" "$OUT/ops.txt" "$OUT/bad.txt" "$OUT/verybad.txt" > "$OUT/cells.txt" || true
