#!/usr/bin/env python3
"""Fails when a static analysis run reports a finding that the baseline does not list.

usage: findings_gate.py check|update BASELINE FILE...
Each FILE is a SARIF log (GCC) or a text log with lines "path:line:col: severity: message [rule]"
(clang-tidy, and cppcheck with --template='{file}:{line}:{column}: {severity}: {message} [{id}]').
A finding is identified by path, rule, message and the text of its source line, so it keeps its
identity when lines are added above it."""
import hashlib, json, os, re, sys

LINE = re.compile(r'^(?P<path>[^\s:][^:]*):(?P<line>\d+):(?P<col>\d+): (?P<sev>\w+): (?P<msg>.*) \[(?P<rule>[^\]]+)\]$')

def source_line(path, number):
    try:
        with open(path, encoding='utf-8', errors='replace') as f:
            return f.read().splitlines()[number - 1].strip()
    except (OSError, IndexError):
        return ''

def finding(path, line, rule, msg):
    path = os.path.relpath(os.path.normpath(path))
    key = '\n'.join((path, rule, msg, source_line(path, line)))
    return hashlib.sha1(key.encode()).hexdigest()[:12], path, line, rule, msg

def read(name):
    found = []
    if name.endswith('.sarif'):
        for run in json.load(open(name))['runs']:
            for r in run['results']:
                loc = r['locations'][0]['physicalLocation']
                uri = loc['artifactLocation']['uri']
                uri = os.path.join(os.path.dirname(name), uri)
                found.append(finding(uri, loc['region']['startLine'], r.get('ruleId', '?'), r['message']['text']))
    else:
        for text in open(name, encoding='utf-8', errors='replace'):
            m = LINE.match(text.rstrip())
            if m:
                found.append(finding(m['path'], int(m['line']), m['rule'], m['msg']))
    return found

def main():
    mode, baseline, files = sys.argv[1], sys.argv[2], sys.argv[3:]
    found = {}
    for name in files:
        for f in read(name):
            found.setdefault(f[0], f)
    if mode == 'update':
        with open(baseline, 'w') as out:
            for fp, path, line, rule, msg in sorted(found.values(), key=lambda f: (f[1], f[3], f[4])):
                out.write(f'{fp} {path} {rule} {msg}\n')
        print(f'baseline: {len(found)} findings written to {baseline}')
        return 0
    known = {}
    for text in open(baseline):
        if text.strip() and not text.startswith('#'):
            known[text.split()[0]] = text.rstrip()
    new = [f for fp, f in found.items() if fp not in known]
    fixed = [t for fp, t in known.items() if fp not in found]
    for fp, path, line, rule, msg in sorted(new, key=lambda f: (f[1], f[2])):
        print(f'NEW    {path}:{line} [{rule}]\n         {msg}')
    for t in fixed:
        fields = t.split()
        print(f'FIXED  {fields[1]} [{fields[2]}], remove it from the baseline')
    print(f'{len(found)} findings, {len(known)} in the baseline, {len(new)} new, {len(fixed)} fixed')
    return 1 if new else 0

sys.exit(main())
