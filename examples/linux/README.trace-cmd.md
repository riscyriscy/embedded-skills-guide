# examples/linux, trace-cmd in an x86-64 guest

Scripts for the section on trace-cmd in Chapter 13 of Volume 2. The arm64 image of `trace/` has no trace-cmd, so these scripts build a separate x86-64 Ubuntu guest.

| File | Purpose |
|---|---|
| `tracecmd-guest.sh <directory>` | as root: debootstrap a minimal Ubuntu 24.04 with trace-cmd, install `linux-image-virtual`, and make a 900 MB ext4 image |
| `trace-cmd/guest-run.sh` | the init program of the guest: runs the trace-cmd sessions and powers the machine off |
| `tracecmd-run.sh <directory>` | boots the guest in QEMU (machine q35, software emulation, 2 processors, 1 GiB) and prints the output of the sessions |

```
sudo examples/linux/tracecmd-guest.sh /tmp/tcg
examples/linux/tracecmd-run.sh /tmp/tcg > /tmp/tc.txt
```

The run takes about a minute of wall time. The times in the output belong to the virtual machine, and the counts of events change from run to run.
