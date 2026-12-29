#!/bin/bash
set -euo pipefail
R=research/fork24
{ python3 "$R/dev.py" saved; python3 "$R/analyze.py" saved; python3 "$R/check.py" saved; python3 "$R/repeat.py" saved; python3 "$R/second.py" saved; python3 "$R/hold.py" saved; } | diff -u "$R/report.log" -
echo 'Paths, branch replay and metrics verified.'
