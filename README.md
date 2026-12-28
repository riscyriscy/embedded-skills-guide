# sensorfw: companion code for the Embedded Skills Guide

Source code of the running project of "Embedded Skills Guide" (C. Paul Gordon, Embedded Think, November 2026), published as two volumes: Volume 1, Tools, Build and Test (Chapters 1 to 19), and Volume 2, RTOS, Linux and Release (Chapters 1 to 17). Each volume numbers its chapters from 1, so a chapter in the listings and comments of this repository always names its volume, as in Chapter 2 of Volume 2.
Every chapter of the book builds, tests, formats, debugs or ships this project, and every listing in the book
comes from this repository.

`sensorfw` is small on purpose. A ring buffer keeps the newest samples of a sensor, and a library computes their
mean and median. A platform layer hides the differences between the build machine and a Cortex-M4. A demo
program, a unit test and the scripts of the book complete it.

## Quick start

```
git clone https://github.com/riscyriscy/embedded-skills-guide
cd embedded-skills-guide
tools/check_env.sh        # lists the tools that are missing
tools/ci.sh all           # host build, tests, target build under QEMU, static checks
```

`tools/ci.sh` is the one script that GitHub Actions (`.github/`), GitLab CI (`.gitlab-ci.yml`) and Jenkins
(`Jenkinsfile`) call, so a stage that fails on the server fails the same way on your machine. A single stage
runs alone, for example `tools/ci.sh m4`. The tools that each stage needs and their versions are in the book,
Chapter 1 of Volume 1, and in `docker/`.

## Layout

| Path | Contents |
|---|---|
| `lib/`, `lib/filters/` | The `sensor` library (ring buffer, mean, version stamp) and the `filters` library (median of three) |
| `platform/` | `platform.h`, a `host` implementation and an `arm-m4` implementation with startup code and a linker script |
| `app/`, `test/` | `sensor_demo` and the unit test `test_sensor` |
| `cmake/`, `CMakeLists.txt`, `CMakePresets.json`, `Makefile` | The CMake build with a toolchain file and presets, and the same build written by hand |
| `docker/` | The build image with pinned tools and the image of the pipeline |
| `tools/`, `tools/sfw/` | Scripts for checks, size reports, changelogs, requirement tracing, secret scans, battery estimates, debugging, the release and the documentation build, and a Python dashboard of pipeline reports |
| `docs/`, `mkdocs.yml` | The documentation site, the Doxygen settings and the review checklist |
| `examples/` | Programs for the language, static analysis, linker layout, testing, practice, design pattern, size, process, concurrency, tracing, security, Linux, debugging, update and documentation chapters; the project build does not use them. `examples/run.sh` builds and runs one of them for the host or the Cortex-M4 |
| `.clang-format`, `.clang-tidy`, `.clangd`, `.editorconfig`, `.vscode/`, `.githooks/` | Editor, formatter, analyzer and hook settings |

The history has roughly one commit for each part of the two volumes, from the tooling of Volume 1 to the Linux hardware examples, so `git log` shows the project as it stood after each part. The commit titles number the parts through both volumes: Parts 1 to 4 are the parts of Volume 1, and Parts 5 to 8 are the four parts of Volume 2. The tag `v0.1.0` marks the first commit.

## FreeRTOS and Zephyr examples

The programs under `examples/freertos/` are a larger set than Chapter 2 of Volume 2 explains. That chapter is a working tour of the kernel. The full set is explained in The Embedded FreeRTOS Handbook (https://github.com/riscyriscy/freertos-handbook): critical sections, the deferral of interrupt work, notifications, queues, measurement, timers, stream buffers, static allocation and the crash record. The build and the tests of this repository still cover every program.

`examples/zephyr/app-manifest/west.yml` is the manifest of an application repository that imports Zephyr 4.5.0 with three modules. Chapter 3 of Volume 2 shows how to use it: copy the directory into a git repository of its own and run `west init -l` on it.

## C++ unit tests

`examples/testing/cpp/` is a second CMake project with GoogleTest tests for the C++ ring buffer template in `examples/modern-cpp/ringbuf.hpp`. Chapter 13 of Volume 1 explains it. It needs the `libgtest-dev` package (1.14.0 was used) and runs on the host only:

```
cmake -S examples/testing/cpp -B build/testing-cpp -G Ninja
cmake --build build/testing-cpp
ctest --test-dir build/testing-cpp
```

## Third-party code

`examples/freertos/FreeRTOS-Kernel/` holds the files of FreeRTOS-Kernel V11.3.3 that the examples build, under the
MIT license of that project (`LICENSE.md` in the same directory). `examples/testing/unity/` holds the Unity test
framework under its MIT license (`LICENSE.txt`). Everything else is under the license in `LICENSE`.

## License

MIT. See `LICENSE`.
