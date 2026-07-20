#!/usr/bin/env python3
"""Dumps the trailing 7168-byte TAIL region (file offset [0x10000, 0x11C00))
of an .E2O image -- this is NOT Z80 code (see docs/memory-map-hypothesis.md),
so it's inspected here instead of imported into Ghidra as a program. It's a
byte-ramp lookup table followed by a fixed-width (32-byte stride, 12
printable chars + padding) preset-name string table, then zero padding.

Usage: scripts/dump_tail_data.py images/EMUIIOS31.E2O
"""
import re
import sys

TAIL_START = 0x10000
TAIL_END = 0x11C00


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 1
    with open(sys.argv[1], "rb") as f:
        data = f.read()
    tail = data[TAIL_START:TAIL_END]
    print(f"TAIL region: {len(tail)} bytes (file offset 0x{TAIL_START:x}-0x{TAIL_END:x})\n")

    strings = re.finditer(rb"[\x20-\x7e]{4,}", tail)
    seen = set()
    print("Printable strings (deduplicated):")
    for m in strings:
        s = m.group().decode("ascii")
        if s in seen:
            continue
        seen.add(s)
        print(f"  +0x{TAIL_START + m.start():05x}  {s!r}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
