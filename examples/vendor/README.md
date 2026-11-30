# examples/vendor

Programs for Chapter 7 of Volume 1 of the Embedded Skills Guide, the section on vendor code and a baseline of findings.

| File | Purpose |
|---|---|
| `sdk/chip_hal.h` | a vendor header as delivered: macros without parentheses, a register macro, a signed shift into the sign bit, a path that returns an uninitialized value |
| `app/app_main.c`, `app/app_sensor.c` | application files that include it and use its macros |
| `check.sh` | runs GCC (SARIF), clang-tidy and cppcheck over `app/` and compares the findings with `baseline.txt`; `check.sh update` rewrites the baseline |
| `findings_gate.py` | the comparison: a finding is the hash of file, rule, message and source line, so line numbers do not matter |
| `misra.sh` | the MISRA C:2012 addon of cppcheck with the findings of `sdk/` left out and one inline deviation |
| `baseline.txt` | the findings that are known |

Run the gate from the root of the repository:

```
examples/vendor/check.sh
```

Compare the effect of `-I` and `-isystem` on the compiler:

```
gcc -std=c17 -O2 -Wall -Wextra -Wconversion -Wsign-conversion -c -o /dev/null -isystem examples/vendor/sdk examples/vendor/app/app_sensor.c
```
