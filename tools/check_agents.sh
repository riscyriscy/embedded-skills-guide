#!/bin/bash
# Checks that what AGENTS.md names still exists: every path in backticks, and every stage that a
# "tools/ci.sh" command names. Chapter 19 of Volume 1. Usage: tools/check_agents.sh [file]
# Exit status 1 when anything is missing. Run it from the pipeline, since a file of instructions that
# names a script that was renamed makes an assistant run a command that fails.
set -u
root=$(git rev-parse --show-toplevel) && cd "$root" || exit 1
file=${1:-AGENTS.md}
stages=$(sed -n 's/^# Usage: tools\/ci.sh stage \[stage \.\.\.\] *stages: //p' tools/ci.sh)
bad=0 checked=0
# The backticks are the text to match, not a command substitution.
# shellcheck disable=SC2016
while IFS= read -r span; do
    case $span in
        tools/ci.sh\ *)
            for stage in ${span#tools/ci.sh }; do
                checked=$((checked + 1))
                case " $stages " in *" $stage "*) ;; *) echo "$file: no such stage: $stage"; bad=1 ;; esac
            done ;;
        */*|.clang-format|README.md)
            path=${span%% *}
            checked=$((checked + 1))
            [ -e "$path" ] || { echo "$file: missing: $path"; bad=1; } ;;
    esac
done < <(grep -o '`[^`]*`' "$file" | tr -d '`')
echo "$file: $checked names checked, status $bad"
exit $bad
