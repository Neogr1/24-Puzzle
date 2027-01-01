#!/bin/bash
set -euo pipefail
R=research/stream24
temporary=$(mktemp)
trap 'rm -f "$temporary"' EXIT
python3 "$R/study.py" saved | tee "$temporary"
diff -u "$R/paired.log" "$temporary"
python3 "$R/factor.py" saved | tee "$temporary"
diff -u "$R/factor.log" "$temporary"
python3 "$R/probe.py" saved | tee "$temporary"
diff -u "$R/progress.log" "$temporary"
