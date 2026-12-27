#!/bin/bash
set -euo pipefail
R=research/relay
{ python3 "$R/assess.py" saved; python3 "$R/check_extra.py" saved; python3 "$R/repeat.py" saved; } | diff -u "$R/report.log" -
echo 'All paths and summary checks passed.'
