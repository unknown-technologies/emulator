#!/usr/bin/env bash
# Imports both Emulator II OS images into a headless Ghidra project as raw
# Z80 binaries and runs Ghidra's standard auto-analysis on each.
#
# Each 72704-byte .E2O file holds more than the Z80's 64KB address space, so
# it can't be imported as one block. It splits cleanly into:
#
#   LOW:  file bytes [0x0000, 0x10000)  (65536 B, one full bank) @ 0x0000
#   TAIL: file bytes [0x10000, 0x11C00) (7168 B)                  -- DATA, not code
#
# LOW is address == file offset, confirmed by cross-reference evidence (code
# in the low file offsets jumps to addresses that, taken as raw file
# offsets, land on coherent strings/code -- see docs/memory-map-hypothesis.md
# for the full story, including the earlier wrong 0x1C00-split hypothesis
# this replaces). TAIL is not imported as a Ghidra program at all: it's a
# preset-name string table + a byte-ramp lookup table, not Z80 code, so
# there's no "base address" for it to disassemble from. See
# scripts/dump_tail_data.py to inspect it.
#
# Produces 2 Ghidra programs in a project named "EmulatorII":
#   EMUIIOS31.E2O    (floppy OS)
#   EMUIIOS31HD.E2O  (hard-disk OS)
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GHIDRA_INSTALL_DIR="$(cat "$HERE/.ghidra-install-dir" 2>/dev/null || true)"
if [ -z "${GHIDRA_INSTALL_DIR:-}" ] || [ ! -d "$GHIDRA_INSTALL_DIR" ]; then
  echo "Ghidra not found -- run scripts/setup.sh first." >&2
  exit 1
fi

WORK="$HERE/work"
BIN="$WORK/bin"
PROJ="$WORK/project"
PROJNAME="EmulatorII"
ANALYZE="$GHIDRA_INSTALL_DIR/support/analyzeHeadless"

mkdir -p "$BIN" "$PROJ"

for file in "EMUIIOS31.E2O" "EMUIIOS31HD.E2O"; do
  cp -f "$HERE/images/$file" "$BIN/$file"
  echo "=== importing $file  (offset=0 len=0x10000 base=0x0000) ==="
  "$ANALYZE" "$PROJ" "$PROJNAME" \
    -import "$BIN/$file" \
    -loader BinaryLoader -loader-baseAddr 0 \
    -loader-fileOffset 0 -loader-length 0x10000 -loader-blockName RAM \
    -processor z80:LE:16:default \
    -overwrite -analysisTimeoutPerFile 300
done

echo
echo "==> Import complete. Ghidra project at $PROJ/$PROJNAME"
echo "    Next: scripts/export_evidence.sh"
