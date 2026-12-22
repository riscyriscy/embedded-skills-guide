#!/usr/bin/env python3
"""Adds up the memory budgets of a design and checks them against the part.

A budget file is a CSV with the columns group, component, flash_budget, flash_measured, ram_budget,
ram_measured and note. A measured column stays empty until the component has been built. The tool prints one
row for each group, or for each component with --detail, then the totals against the limits with a margin
for growth. It exits with status 1 when a total is over the limit, or a measured value is over its budget.

Usage: tools/budget.py <budget.csv> --flash <bytes> --ram <bytes> [--margin <percent>] [--detail]
"""
import argparse
import csv
import sys


def number(text):
    return int(text) if text.strip() else None


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.strip().splitlines()[0])
    ap.add_argument("csv")
    ap.add_argument("--flash", type=int, required=True, help="bytes of flash for the application")
    ap.add_argument("--ram", type=int, required=True, help="bytes of RAM")
    ap.add_argument("--margin", type=float, default=25.0, help="percent of each limit kept free")
    ap.add_argument("--detail", action="store_true", help="one row for each component")
    args = ap.parse_args(argv[1:])

    with open(args.csv, newline="") as f:
        rows = list(csv.DictReader(f))
    status = 0
    groups = {}
    for r in rows:
        key = r["component"] if args.detail else r["group"]
        g = groups.setdefault(key, [0, 0, 0, 0, 0])
        g[0] += number(r["flash_budget"]) or 0
        g[2] += number(r["ram_budget"]) or 0
        for slot, col, budget in ((1, "flash_measured", "flash_budget"), (3, "ram_measured", "ram_budget")):
            m = number(r[col])
            if m is not None:
                g[slot] += m
                g[4] += 1
                if m > (number(r[budget]) or 0):
                    status = 1
                    print(f"OVER  {r['component']}: {col} {m} is above its budget {r[budget]}")
    width = max(len(k) for k in groups) + 2
    print(f"{'':{width}}{'flash budget':>13}{'measured':>10}{'RAM budget':>12}{'measured':>10}")
    for key, (fb, fm, rb, rm, n) in groups.items():
        print(f"{key:{width}}{fb:>13}{fm if fm else '':>10}{rb:>12}{rm if rm else '':>10}")
    fb = sum(g[0] for g in groups.values())
    rb = sum(g[2] for g in groups.values())
    fm = sum(g[1] for g in groups.values())
    rm = sum(g[3] for g in groups.values())
    print(f"{'total':{width}}{fb:>13}{fm if fm else '':>10}{rb:>12}{rm if rm else '':>10}")
    keep = 1 - args.margin / 100
    for name, used, limit in (("flash", fb, args.flash), ("RAM", rb, args.ram)):
        allowed = int(limit * keep)
        verdict = "within the margin" if used <= allowed else "OVER the margin"
        if used > allowed:
            status = 1
        print(f"{name}: {used} of {limit}, {100 * used / limit:.1f} percent; "
              f"limit with a margin of {args.margin:g} percent is {allowed}: {verdict}")
    measured = sum(1 for r in rows if r["flash_measured"].strip() or r["ram_measured"].strip())
    print(f"measured so far: {measured} of {len(rows)} components")
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv))
