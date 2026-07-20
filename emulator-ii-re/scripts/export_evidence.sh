#!/usr/bin/env bash
# Runs `ghidra-bridge export all` against each of the 4 imported programs,
# writing evidence JSON (decompile, xrefs, strings, pcode, cfg) that
# auto-re-agent consumes. Mirrors what's already checked into exports/ so
# you can regenerate it after re-running Ghidra analysis.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GHIDRA_INSTALL_DIR="$(cat "$HERE/.ghidra-install-dir" 2>/dev/null || true)"
if [ -z "${GHIDRA_INSTALL_DIR:-}" ] || [ ! -d "$GHIDRA_INSTALL_DIR" ]; then
  echo "Ghidra not found -- run scripts/setup.sh first." >&2
  exit 1
fi

# shellcheck disable=SC1091
source "$HERE/.venv/bin/activate"
export GHIDRA_INSTALL_DIR

WORK="$HERE/work"
PROJ="$WORK/project"
PROJNAME="EmulatorII"

declare -A PROGRAMS=(
  [boot_fd]="EMUIIOS31.E2O"
  [boot_hd]="EMUIIOS31HD.E2O"
  [main_fd]="EMUIIOS31FD_main.bin"
  [main_hd]="EMUIIOS31HD_main.bin"
)

for label in "${!PROGRAMS[@]}"; do
  prog="${PROGRAMS[$label]}"
  cat > "$HERE/.ghidra-bridge.yaml" <<EOF
ghidra:
  install_dir: $GHIDRA_INSTALL_DIR
  project_dir: $PROJ
  project_name: $PROJNAME
  program_name: $prog
paths:
  export_dir: $HERE/exports/$label
EOF
  echo "=== exporting $prog -> exports/$label ==="
  (cd "$HERE" && ghidra-bridge --config "$HERE/.ghidra-bridge.yaml" export all)
done

echo
echo "==> Export complete. See exports/{boot_fd,boot_hd,main_fd,main_hd}/"
