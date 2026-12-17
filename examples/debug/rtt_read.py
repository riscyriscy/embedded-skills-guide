"""The host side of the RTT style channel of rtt_lite.c, as a gdb script: what a debug probe does. Source it in
gdb-multiarch, connected to a target, and call rtt_find() once and rtt_read() at every stop where the program
may have written."""
import struct

import gdb

ID = b"SEGGER RTT"
control = None


def rtt_find(start=0x20000000, size=0x400000):
    global control
    inferior = gdb.selected_inferior()
    control = int(inferior.search_memory(start, size, ID))
    print("control block found at 0x%08x" % control)
    header = bytes(inferior.read_memory(control, 24))
    max_up, max_down = struct.unpack_from("<ii", header, 16)
    print("up buffers %d, down buffers %d" % (max_up, max_down))


def rtt_read():
    inferior = gdb.selected_inferior()
    up = control + 24
    name, buf, size, wr, rd, flags = struct.unpack("<IIIIII", bytes(inferior.read_memory(up, 24)))
    count = (wr - rd) % size
    print("up buffer 0: size %d, WrOff %d, RdOff %d, %d bytes waiting" % (size, wr, rd, count))
    data = b""
    while rd != wr:
        chunk = wr - rd if wr > rd else size - rd
        data += bytes(inferior.read_memory(buf + rd, chunk))
        rd = (rd + chunk) % size
    inferior.write_memory(up + 16, struct.pack("<I", rd))  # RdOff: the probe tells the target that it has read
    for line in data.decode().splitlines():
        print("  | " + line)
