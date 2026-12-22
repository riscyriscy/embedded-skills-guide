# examples/security

Programs for Chapter 15 of Volume 2 of the Embedded Skills Guide, security practice.

| File | Purpose |
|---|---|
| `stack_guard.c` | an overflow of a stack buffer, with and without `-fstack-protector-strong` |
| `startup_mpu.c`, `mpu_demo.c` | MPU regions on a Cortex-M4: a write to read only memory (`-DTEST=1`) and a fetch from RAM (`-DTEST=2`) |
| `compare.c`, `count.sh` | a leaky and a constant time comparison, and the instruction counts of both (needs valgrind) |
| `secure_entry.c`, `secure.ld` | a TrustZone-M secure entry point, compiled and linked with `-mcmse` |
| `tz_secure.c`, `tz_nonsecure.c`, `startup_tz.c`, `tz_secure.ld`, `tz_ns.ld`, `tz.sh` | the secure image, the non-secure image with its own MPU, their start-up code and linker scripts, and the script that builds both and runs them in QEMU on the machine `mps2-an505`: `examples/security/tz.sh 1` writes to a read only block, `examples/security/tz.sh 2` reads secure RAM from the non-secure state |

Run the guard:

```
STARTUP=examples/practice/startup_irq.c examples/run.sh m4 -O1 -Wall -Wextra \
    -fstack-protector-strong examples/security/stack_guard.c
```
