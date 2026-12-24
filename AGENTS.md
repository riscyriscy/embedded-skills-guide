# AGENTS.md

Instructions for coding assistants that work in this repository. People read it too.

## Commands

- `tools/check_env.sh` lists the tools that are missing.
- `tools/ci.sh host` builds the unit tests and runs them on the host. `tools/ci.sh all` runs every stage.
- `tools/ci.sh m4` builds for the Cortex-M4 and runs the tests in QEMU.
- `tools/ci.sh static` runs the static checks.
- `tools/ci.sh docs` builds the documentation.

## Rules

- Run `tools/ci.sh host static` before you propose a change, and report the result lines as they are.
- Format C and C++ with the settings of `.clang-format`.
- A commit message starts with a type: feat, fix, perf, docs, test, build, refactor or chore. A breaking change has "!" after the type.
- A change in behavior has a test in `test/`. A test that checks a requirement carries its tag, REQ-nnn, and `tools/trace.py` must not report NO TEST for a requirement that had a test before the change.
- Check your change against `docs/review-checklist.md`. No heap allocation after start-up, no printf in an interrupt handler, and every buffer has a named size.
- Do not edit `examples/freertos/FreeRTOS-Kernel/` or `examples/testing/unity/`. They are third party code.
- Do not write a key, a token or a password into any file. `tools/secret_scan.sh` must report no finding.
- Do not change a limit in `tools/ci.sh` (coverage, flash, RAM) to make a stage pass. Say which stage fails and why.

## Where things are

`README.md` has the layout of the repository. The examples of the book are under `examples/` and the project build does not use them.
