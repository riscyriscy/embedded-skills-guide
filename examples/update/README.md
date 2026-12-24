# examples/update

Programs for Chapter 12 of Volume 2.

| File | Purpose |
|---|---|
| `ab_sim.py` | a device with two slots, a boot counter and a rollback; "selftest" cuts the power at every step |
| `trust_sim.py` | a model of a bootloader's checks: signature, hash, security counter, revoked keys; "demo" runs the cases of the chapter |
| `mcuboot_sim.sh` | builds the simulator of MCUboot 2.5.0 from a checkout and runs six of its tests: a damaged signature, revert, a confirmed image, the version check and two security counter checks |
| `make_bundle.sh` | a RAUC bundle for a root file system image, with a test CA and a test signing certificate |
| `system.conf` | the RAUC configuration of a device that installs the bundle: two slots and U-Boot |

The release itself is made by `tools/release.sh` and checked by `tools/verify_release.sh`.
