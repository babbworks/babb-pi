"""Export Babb's experimental reference-JSON journal over USB."""
import argparse
import time
from pathlib import Path

import serial

parser = argparse.ArgumentParser()
parser.add_argument("output", type=Path)
parser.add_argument("--port", default="/dev/ttyACM1")
args = parser.parse_args()
lines = []
with serial.Serial(args.port, 115200, timeout=1) as port:
    port.reset_input_buffer()
    port.write(b"j")
    deadline = time.monotonic() + 30
    collecting = False
    while time.monotonic() < deadline:
        line = port.readline()
        if not line:
            continue
        if line.strip() == b"BABB_EXPERIMENTAL_GEN2_JSONL_BEGIN":
            collecting = True
        elif line.strip() == b"BABB_EXPERIMENTAL_GEN2_JSONL_END" and collecting:
            break
        elif collecting:
            lines.append(line.decode("utf-8").rstrip("\r\n"))
    else:
        raise TimeoutError("Incomplete journal export")
with args.output.open("x", encoding="utf-8") as target:
    for line in lines:
        target.write(line + "\n")
print(f"Exported {len(lines)} experimental records to {args.output}")
