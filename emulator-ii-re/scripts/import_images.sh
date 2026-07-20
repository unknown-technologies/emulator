#!/usr/bin/env bash
# Imports both Emulator II OS images into a headless Ghidra project as raw
# Z80 binaries and runs Ghidra's standard auto-analysis on each.
#
# Each 72704-byte .E2O file is split into two Ghidra *programs* rather than
# imported as one flat block, because the Z80's 16-bit address bus tops out
# at 65536 bytes and 72704 > 65536. The split point and both base addresses
# are a working hypothesis, not confirmed fact -- see
# docs/memory-map-hypothesis.md for the evidence and how to challenge it:
#
#   BOOT segment:  file bytes [0x0000, 0x1C00)   (7168 B / 2 "tracks")  @ 0x0000
#   MAIN segment:  file bytes [0x1C00, 0x11C00)  (65536 B, full bank)   @ 0x0000
#
# This produces 4 Ghidra programs in a project named "EmulatorII":
#   EMUIIOS31.E2O          (floppy OS, BOOT segment)
#   EMUIIOS31HD.E2O        (hard-disk OS, BOOT segment)
#   EMUIIOS31FD_main.bin   (floppy OS, MAIN segment)
#   EMUIIOS31HD_main.bin   (hard-disk OS, MAIN segment)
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

import_one() {
  local src="$1" out_name="$2" file_offset="$3" length="$4" block="$5"
  if [ "$(cd "$(dirname "$src")" && pwd)/$(basename "$src")" != "$BIN/$out_name" ]; then
    cp -f "$src" "$BIN/$out_name"
  fi
  echo "=== importing $out_name  (offset=$file_offset len=$length base=0x0000) ==="
  "$ANALYZE" "$PROJ" "$PROJNAME" \
    -import "$BIN/$out_name" \
    -loader BinaryLoader -loader-baseAddr 0 \
    -loader-fileOffset "$file_offset" -loader-length "$length" -loader-blockName "$block" \
    -processor z80:LE:16:default \
    -overwrite -analysisTimeoutPerFile 300
}

for pair in "EMUIIOS31.E2O:EMUIIOS31FD" "EMUIIOS31HD.E2O:EMUIIOS31HD"; do
  file="${pair%%:*}"
  base="${pair##*:}"
  import_one "$HERE/images/$file" "$file" 0 0x1C00 BOOT
  cp -f "$BIN/$file" "$BIN/${base}_main.bin"
  import_one "$BIN/${base}_main.bin" "${base}_main.bin" 0x1C00 0x10000 MAIN
done

echo
echo "==> Import complete. Ghidra project at $PROJ/$PROJNAME"
echo "    Next: scripts/export_evidence.sh"
