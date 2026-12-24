#!/usr/bin/env python3
"""Prints the call of tools/ci.sh that each job or stage of the three pipeline files makes.

Usage, from the root of the repository: python3 tools/list_calls.py
"""
import re
from pathlib import Path

CALL = re.compile(r"tools/ci\.sh[^'\"\]]*")

# File, system, word for one unit, and the line that opens one.
PIPELINES = (
    (".github/workflows/ci.yml", "GitHub Actions", "job", r"^  ([\w-]+):\s*$"),
    (".gitlab-ci.yml", "GitLab CI", "job", r"^([\w-]+):\s*$"),
    ("Jenkinsfile", "Jenkins", "stage", r"^\s*stage\('([^']+)'\)"),
)

for path, system, kind, opening in PIPELINES:
    name = ""
    for line in Path(path).read_text().splitlines():
        if match := re.match(opening, line):
            name = match.group(1)
        if line.lstrip().startswith(("#", "//")):
            continue
        if call := CALL.search(line):
            print(f"{system:<15} {kind} {name:<8} {call.group().rstrip()}")
