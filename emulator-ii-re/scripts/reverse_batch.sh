#!/usr/bin/env bash
# Runs `re-agent reverse --address` over up to N not-yet-attempted functions
# in one of the 4 imported programs, picked from exports/<target>/_index.json
# ordered by caller count (a cheap proxy for "probably a real, load-bearing
# routine" over unreferenced data Ghidra mis-identified as a function).
#
# Each of the 4 targets gets its own re-agent.yaml (output.report_dir /
# session_file) and, via GHIDRA_EXPORT_DIR, its own ghidra-bridge evidence --
# addresses collide across programs (they all start from 0x0000), so sharing
# a single progress file across targets would silently treat "0x0000 done in
# boot_fd" as "0x0000 done in main_hd" too. Don't bypass this by hand-rolling
# `re-agent reverse` calls across targets without the matching --config.
#
# This is a convenience wrapper, not part of auto-re-agent itself -- the
# upstream tool's --class flag doesn't apply here since flat firmware has no
# classes. Each address still goes through the full reverser/checker loop
# and makes real LLM calls, so start with a small N.
#
# Usage: scripts/reverse_batch.sh <boot_fd|boot_hd|main_fd|main_hd> [N]
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TARGET="${1:?Usage: reverse_batch.sh <boot_fd|boot_hd|main_fd|main_hd> [N]}"
N="${2:-5}"

case "$TARGET" in
  main_fd) CONFIG="$HERE/re-agent.yaml" ;;
  boot_fd|boot_hd|main_hd) CONFIG="$HERE/config/re-agent.$TARGET.yaml" ;;
  *) echo "Unknown target: $TARGET (expected boot_fd, boot_hd, main_fd, or main_hd)" >&2; exit 1 ;;
esac

EXPORT_DIR="$HERE/exports/$TARGET"
export GHIDRA_EXPORT_DIR="$EXPORT_DIR"

# shellcheck disable=SC1091
source "$HERE/.venv/bin/activate" 2>/dev/null || true
cd "$HERE"

python3 -c "import yaml; print(yaml.safe_load(open('$CONFIG'))['output']['session_file'])" > /tmp/.progress_file_name.$$
PROGRESS_FILE="$HERE/$(cat /tmp/.progress_file_name.$$)"
rm -f /tmp/.progress_file_name.$$

python3 - "$EXPORT_DIR" "$N" "$PROGRESS_FILE" "$CONFIG" <<'PYEOF'
import json, sys, subprocess

export_dir, n, progress_file, config = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]

with open(f"{export_dir}/_index.json") as f:
    index = json.load(f)

try:
    with open(progress_file) as f:
        done = set(json.load(f).get("functions", {}).keys())
except FileNotFoundError:
    done = set()

def norm(addr):
    a = addr.split(":")[-1].lower()
    return a.zfill(8)

candidates = sorted(
    index.items(), key=lambda kv: kv[1].get("num_callers", 0), reverse=True
)

picked = [addr for addr, info in candidates if norm(addr) not in done][:n]

if not picked:
    print("Nothing left to do (or N=0) for this target.")

for addr in picked:
    print(f"\n=== re-agent --config {config} reverse --address {addr} ({index[addr]['name']}) ===", flush=True)
    subprocess.run(["re-agent", "--config", config, "reverse", "--address", addr], check=False)
PYEOF
