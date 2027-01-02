#!/usr/bin/env python3
"""Worst-case stack depth from the call graph files of GCC.

Build with -fcallgraph-info=su. GCC writes a .ci file for each object, with one node for each
function, the frame size of the function and one edge for each call. This script merges the files of a link,
follows the calls from one or more root functions, and adds the frames along the deepest chain.

A result is a bound only when the chain has no unknown frames, no call through a pointer and no recursion, and the
script lists each of the three. It adds nothing for the registers that an interrupt pushes: give them with --extra.

Usage: stack_depth.py [--extra BYTES] [--cut NAME] [--assume NAME=BYTES] [--quiet] ROOT [ROOT ...] FILE.ci [FILE.ci ...]
       stack_depth.py --list FILE.ci ...        (the frame of every function, largest first)

The files must be those of one link: the .ci files of two programs that both define main would be merged.
"""
import argparse
import re
import sys

NODE = re.compile(r'node: \{ title: "([^"]*)" label: "([^"]*)"')
EDGE = re.compile(r'edge: \{ sourcename: "([^"]*)" targetname: "([^"]*)"')
FRAME = re.compile(r'(\d+) bytes \((static|dynamic|dynamic,bounded)\)')


def read_graph(files):
    frame, kind, name, calls = {}, {}, {}, {}
    for path in files:
        with open(path, encoding='utf-8') as f:
            text = f.read()
        for title, label in NODE.findall(text):
            parts = label.split('\\n')
            name.setdefault(title, parts[0])
            m = FRAME.search(label)
            if m:
                frame[title] = int(m.group(1))
                kind[title] = m.group(2)
        for src, dst in EDGE.findall(text):
            calls.setdefault(src, set()).add(dst)
            calls.setdefault(dst, set())
    return frame, kind, name, calls


def resolve(frame, calls):
    """A weak function has the title path:name in its own file, and its callers use the plain name"""
    alias = {}
    for title in list(calls):
        if title not in frame and not title.startswith('__indirect_call'):
            found = [t for t in frame if t.endswith(':' + title)]
            if len(found) == 1:
                alias[title] = found[0]
    return alias


def lookup(name, root):
    """The node titles that a root name can mean: a global function, or a static function with that name"""
    return [t for t, n in name.items() if t == root or n == root or t.endswith(':' + root)]


def worst(root, frame, kind, calls, alias, cut):
    """(depth, chain, problems) for one node. Recursion is cut where it closes and reported."""
    memo, problems = {}, {'unknown': set(), 'indirect': set(), 'recursive': set(), 'dynamic': set()}
    stack = []

    def visit(node):
        node = alias.get(node, node)
        if node in cut:
            return (0, [])
        if node in memo:
            return memo[node]
        if node in stack:
            problems['recursive'].add(node)
            return (0, [])
        stack.append(node)
        own = frame.get(node)
        if node.startswith('__indirect_call'):
            problems['indirect'].add(node)
        elif own is None:
            problems['unknown'].add(node)
        elif kind[node] != 'static':
            problems['dynamic'].add(node)
        best = (0, [])
        for callee in sorted(calls.get(node, ())):
            d = visit(callee)
            if d[0] > best[0] or (d[0] == best[0] and not best[1]):
                best = d
        stack.pop()
        res = ((own or 0) + best[0], [(node, own or 0)] + best[1])
        memo[node] = res
        return res

    depth, chain = visit(root)
    return depth, chain, problems


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--extra', type=int, default=0, help='bytes that an interrupt or a context switch adds')
    ap.add_argument('--cut', action='append', default=[], metavar='NAME',
                    help='ignore a function and its calls, for example a handler that never returns (repeatable)')
    ap.add_argument('--assume', action='append', default=[], metavar='NAME=BYTES',
                    help='the frame of a function that has no .ci file, such as one in the C library (repeatable)')
    ap.add_argument('--list', action='store_true', help='list the frame of every function, largest first')
    ap.add_argument('--quiet', action='store_true', help='print one line for each root')
    ap.add_argument('names', nargs='*', help='root functions, then -- and the .ci files')
    args = ap.parse_args()
    files = [n for n in args.names if n.endswith('.ci')]
    roots = [n for n in args.names if not n.endswith('.ci')]
    if not files:
        ap.error('no .ci files; build with -fcallgraph-info=su')
    frame, kind, name, calls = read_graph(files)
    alias = resolve(frame, calls)
    cut = {t for c in args.cut for t in lookup(name, c)}
    for a in args.assume:
        fn, _, size = a.partition('=')
        for t in lookup(name, fn):
            frame[t], kind[t] = int(size), 'static'
    if args.list:
        for t, b in sorted(frame.items(), key=lambda kv: -kv[1]):
            print('%6d  %s' % (b, name[t]))
        return 0
    status = 0
    for r in roots:
        nodes = lookup(name, r)
        if len(nodes) != 1:
            print('%s: %d functions match' % (r, len(nodes)), file=sys.stderr)
            status = 2
            continue
        depth, chain, problems = worst(nodes[0], frame, kind, calls, alias, cut)
        total = depth + args.extra
        bounded = not any(problems.values())
        if args.quiet:
            print('%s: %d bytes%s' % (r, total, '' if bounded else ' (not a bound)'))
            continue
        print('%s: %d bytes%s' % (r, total, '' if bounded else ' (not a bound)'))
        run = 0
        for node, own in chain:
            run += own
            print('  %4d  %5d  %s' % (own, run, name[node]))
        if args.extra:
            print('  %4d  %5d  (extra)' % (args.extra, run + args.extra))
        for key, label in (('unknown', 'no frame size'), ('indirect', 'call through a pointer'),
                           ('recursive', 'recursion'), ('dynamic', 'dynamic frame')):
            if problems[key]:
                print('  %s: %s' % (label, ', '.join(sorted(name.get(n, n) for n in problems[key]))))
    return status


if __name__ == '__main__':
    sys.exit(main())
