#!/bin/bash
# Rebuild the problem lists, replay paths and verify the stored report without PDBs.
set -euo pipefail
R=research/prism24
t=$(mktemp)
trap 'rm -f "$t"' EXIT
python3 "$R/audit.py" saved | tee "$t"
diff -u "$R/report.log" "$t"
