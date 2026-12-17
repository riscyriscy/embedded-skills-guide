# Connects to QEMU, reads the RTT style channel at both checkpoints of rtt_demo.c.
set pagination off
set confirm off
source examples/debug/rtt_read.py
target remote :1234
break rtt_checkpoint
continue
python rtt_find()
python rtt_read()
continue
python rtt_read()
print rtt_dropped
detach
