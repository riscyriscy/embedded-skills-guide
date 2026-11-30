# examples/layout

Programs for Chapter 8 of Volume 1 of the Embedded Skills Guide, the section on more regions and sections in the linker script. All run under QEMU (machine mps2-an386).

| File | Purpose |
|---|---|
| `layout.ld` | linker script with a guard, a stack for the program, a stack for handlers, and a second RAM called FAST |
| `startup_layout.c` | start-up code that copies `.data` and `.fast`, clears `.bss`, and has MemManage, HardFault and SysTick vectors |
| `rodata.c` | four tables, with and without `const`: which of them take RAM |
| `fast_ram.c` | a function and variables in the second RAM, copied from flash at start-up |
| `stack_overflow.c` | a recursion that overflows the stack, with `-DGUARD=0` (project layout, no guard) and `-DGUARD=1` (guard marked no access by the MPU) |
| `vtor.c` | the vector table copied to RAM, one entry replaced, and VTOR written |
| `run_all.sh` | builds and runs all of them and prints the output used in the chapter |

Run everything from the root of the repository:

```
examples/layout/run_all.sh
```
