#!/usr/bin/env bash
# Runs `re-agent reverse --address` over up to N not-yet-attempted functions
# from the currently active ghidra-bridge target (see ghidra-bridge.yaml),
# picked from exports/<target>/_index.json ordered by caller count (a cheap
# proxy for "probably a real, load-bearing routine" over unreferenced data
# Ghidra mis-identified as a function).
#
# This is a convenience wrapper, not part of auto-re-agent itself -- the
# upstream tool's --class flag doesn't apply here since flat firmware has no
# classes. Each address still goes through the full reverser/checker loop
# and makes real LLM calls, so start with a small N.
#
# Usage: scripts/reverse_batch.sh [N] [export_dir]
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
N="${1:-5}"
EXPORT_DIR="${2:-exports/main_fd}"

# shellcheck disable=SC1091
source "$HERE/.venv/bin/activate" 2>/dev/null || true
cd "$HERE"

PROGRESS_FILE="re-agent-progress.json"

python3 - "$EXPORT_DIR" "$N" "$PROGRESS_FILE" <<'PYEOF'
import json, sys, subprocess

export_dir, n, progress_file = sys.argv[1], int(sys.argv[2]), sys.argv[3]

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

for addr in picked:
    print(f"\n=== re-agent reverse --address {addr} ({index[addr]['name']}) ===")
    subprocess.run(["re-agent", "reverse", "--address", addr], check=False)
PYEOF
