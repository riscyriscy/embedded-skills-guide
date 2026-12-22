#!/usr/bin/env python3
"""Which cells of the state-event matrices do the scenario traces reach?

Usage: cells.py matrix.txt trace.txt [trace.txt ...]
The matrix is the output of "node_fsm matrix", a trace is the output of a scenario ("node_fsm day").
Prints, for each machine, the handled cells that no trace visited. Exit status 1 if there are any.
"""
import re
import sys


def read_matrix(path):
    machines, cur = {}, None
    for line in open(path):
        m = re.match(r"(\w+) machine: (\d+) states, (\d+) events", line)
        if m:
            cur = machines.setdefault(m.group(1), dict(rows=[], events={}))
            continue
        if cur is None:
            continue
        m = re.match(r"  (\w+)\s+([HIX.]+)$", line.rstrip())
        if m:
            cur["rows"].append((m.group(1), m.group(2)))
            continue
        m = re.match(r"\s+([0-9a-f]) = (\w+)", line)
        if m:
            cur["events"][int(m.group(1), 16)] = m.group(2)
    return machines


def main(argv):
    machines = read_matrix(argv[1])
    seen = set()
    for path in argv[2:]:
        for line in open(path):
            if line.startswith("T "):
                p = line.split()
                seen.add((p[2], p[3], p[4]))
    missing = 0
    for name, mach in machines.items():
        handled = [(s, mach["events"][i]) for s, row in mach["rows"] for i, c in enumerate(row) if c == "H"]
        todo = [c for c in handled if (name, c[0], c[1]) not in seen]
        print(f"{name} machine: {len(handled) - len(todo)} of {len(handled)} handled cells are visited")
        for s, e in todo:
            print(f"  not visited: {s} {e}")
        missing += len(todo)
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
