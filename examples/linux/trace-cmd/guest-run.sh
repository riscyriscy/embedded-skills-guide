#!/bin/bash
# Runs as init in the guest of tracecmd-guest.sh. Mounts the file systems that the tools need, runs the three
# trace-cmd sessions of Chapter 14 of Volume 2 on a small workload, and powers the machine off through the magic SysRq trigger, because the minimal system has no poweroff command.
mount -t proc proc /proc
mount -t sysfs sys /sys 2>/dev/null
mount -t devtmpfs dev /dev 2>/dev/null
mount -t tmpfs tmp /tmp
mount -t tracefs tracefs /sys/kernel/tracing
cd /tmp
echo "kernel: $(uname -r)"
trace-cmd --version | grep '^trace-cmd version'
echo "--- trace-cmd list -t"
trace-cmd list -t | tr '\n' ' '; echo
echo "--- trace-cmd list -e sched_switch"
trace-cmd list -e 'sched:sched_switch'
echo "--- record: sched_switch and sched_wakeup while dd runs"
trace-cmd record -q -e sched:sched_switch -e sched:sched_wakeup -o events.dat dd if=/dev/zero of=/dev/null bs=64k count=2000 2>&1 | tail -n 3
ls -l events.dat | awk '{print "events.dat", $5, "bytes"}'
echo "--- report, first lines"
trace-cmd report -i events.dat 2>/dev/null | head -n 14
echo "--- report, number of events of each kind"
trace-cmd report -i events.dat 2>/dev/null | awk '/: sched_/ {n[$4]++} END {for (k in n) print k, n[k]}' | sort
echo "--- record: function_graph for do_sys_openat2 while cat opens a file"
trace-cmd record -q -p function_graph -g do_sys_openat2 --max-graph-depth 3 -o graph.dat cat /etc/hostname 2>&1 | tail -n 2
trace-cmd report -i graph.dat 2>/dev/null | grep -m 1 -A 22 "do_sys_openat2"
echo "--- record: function tracer with a filter on vfs_read"
trace-cmd record -q -p function -l 'vfs_read' -o fn.dat cat /etc/hostname 2>&1 | tail -n 2
trace-cmd report -i fn.dat 2>/dev/null | grep -c vfs_read | awk '{print "vfs_read entries:", $1}'
echo "DONE"
echo o > /proc/sysrq-trigger
sleep 30
