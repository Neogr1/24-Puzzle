#!/bin/bash
# Replay the archived solutions and compare all aggregates. No PDBs required.
set -euo pipefail
R=research/vector24
{ python3 "$R/report.py" saved; python3 "$R/post.py" saved; python3 "$R/stall.py" saved; } | diff -u "$R/report.log" -
echo "All saved paths and aggregate metrics verified"
