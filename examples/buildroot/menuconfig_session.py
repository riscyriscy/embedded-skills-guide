#!/usr/bin/env python3
"""Drives `make menuconfig` the way a person does: search for a symbol, jump to it, edit
the string, save. Usage: menuconfig_session.py <Buildroot output dir> <symbol> <value>
Needs pexpect. The result is the same .config line that utils/config writes."""
import os
import sys
import time

import pexpect

out_dir, symbol, value = sys.argv[1:4]
os.chdir(out_dir)
env = dict(os.environ, TERM="xterm")
child = pexpect.spawn("make menuconfig", env=env, dimensions=(30, 100), timeout=30)


def drain(seconds):
    """Read the screen output so that the terminal buffer never fills."""
    end = time.time() + seconds
    while time.time() < end:
        try:
            child.read_nonblocking(65536, timeout=0.2)
        except pexpect.TIMEOUT:
            pass


def send(keys, wait=1.0):
    child.send(keys)
    drain(wait)


drain(4)
send("/")
send(symbol, 0.5)
send("\r")
send("1")            # jump to the first search result
send("\r")           # edit the string
send("\x7f" * 40, 0.3)
send(value, 0.3)
send("\r")
for _ in range(4):   # leave the submenu and the search screens
    send("\x1b\x1b", 1.2)
send("\t\t\t", 0.5)  # Select, Exit, Help, Save
send("\r")
send("\r")           # accept the file name
send("\r")           # close the confirmation
child.terminate(force=True)
