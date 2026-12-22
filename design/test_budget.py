"""Checks the memory budget of the design against the part. REQ-012 is checked here: the totals of
design/budget.csv stay within the margin of the flash slot and the RAM."""
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
SLOT = 114688    # flash of one application slot: 256 KiB less the bootloader, the log and the other slot
RAM = 65536

result = subprocess.run(
    [sys.executable, str(HERE.parent / "tools" / "budget.py"), str(HERE / "budget.csv"),
     "--flash", str(SLOT), "--ram", str(RAM), "--margin", "25"],
    capture_output=True, text=True)
print(result.stdout, end="")
sys.exit(result.returncode)
