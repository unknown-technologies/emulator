#!/usr/bin/env bash
# Installs Ghidra (with its built-in Z80 processor module) and the Python
# tooling (ghidra-ai-bridge, auto-re-agent) needed by the other scripts in
# this directory. Everything is installed under ./tools and ./.venv, both
# of which are git-ignored -- this script is what reconstructs them.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TOOLS="$HERE/tools"
GHIDRA_VERSION="12.1.2"
GHIDRA_DIR_NAME="ghidra_${GHIDRA_VERSION}_PUBLIC"
GHIDRA_ZIP_NAME="ghidra_${GHIDRA_VERSION}_PUBLIC_20260605.zip"

mkdir -p "$TOOLS"

if [ ! -d "$TOOLS/$GHIDRA_DIR_NAME" ]; then
  echo "==> Downloading Ghidra $GHIDRA_VERSION (this is ~570MB and includes the"
  echo "    stock Z80 SLEIGH processor module under Ghidra/Processors/Z80)"
  URL_PRIMARY="https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_${GHIDRA_VERSION}_build/${GHIDRA_ZIP_NAME}"
  URL_MIRROR="https://sourceforge.net/projects/ghidra.mirror/files/Ghidra_${GHIDRA_VERSION}_build/${GHIDRA_ZIP_NAME}/download"
  curl -fL -o "$TOOLS/$GHIDRA_ZIP_NAME" "$URL_PRIMARY" \
    || curl -fL -o "$TOOLS/$GHIDRA_ZIP_NAME" "$URL_MIRROR"
  echo "==> Extracting..."
  unzip -q "$TOOLS/$GHIDRA_ZIP_NAME" -d "$TOOLS"
  rm -f "$TOOLS/$GHIDRA_ZIP_NAME"
else
  echo "==> Ghidra already present at $TOOLS/$GHIDRA_DIR_NAME"
fi

export GHIDRA_INSTALL_DIR="$TOOLS/$GHIDRA_DIR_NAME"
echo "$GHIDRA_INSTALL_DIR" > "$HERE/.ghidra-install-dir"

if [ ! -d "$HERE/.venv" ]; then
  echo "==> Creating Python venv"
  python3 -m venv "$HERE/.venv"
fi

# shellcheck disable=SC1091
source "$HERE/.venv/bin/activate"
pip install --upgrade pip -q
pip install -r "$HERE/requirements.txt" -q

echo
echo "==> Done. GHIDRA_INSTALL_DIR=$GHIDRA_INSTALL_DIR"
echo "    Next: scripts/import_images.sh, then scripts/export_evidence.sh"
