#!/bin/bash
# Lists the smells that clang-tidy finds in one C file.
# Usage: check.sh <file.c>
set -euo pipefail
file=${1:?usage: check.sh <file.c>}
cd "$(dirname "$0")"
clang-tidy --quiet --config-file=smells.clang-tidy "$file" -- -std=c17 2>/dev/null |
    sed -n 's/^.*\/\([^/]*:[0-9]*\):[0-9]*: warning: /\1: /p; s/^.*: note: \([0-9].*\)$/    \1/p; s/^.*: note: \(nesting level.*\)$/    \1/p'
