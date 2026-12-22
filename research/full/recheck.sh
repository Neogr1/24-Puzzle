#!/usr/bin/env bash
# Run from the repository root. The unpacked paired archive is optional.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1
if [[ $# -gt 1 ]]; then
    echo 'Expected at most one directory with both 30s and 5s shards' >&2
    exit 2
fi
if [[ $# -eq 1 ]]; then
    input=benchmarks/deepcubea496.txt
    dest=$(mktemp -d)
    trap 'rm -rf "$dest"' EXIT
    python3 research/full/score.py "$input" "$1" "$dest/combined.csv" 10
    python3 research/rank/score.py "$input" "$1" "$dest/short.csv"
    cmp "$dest/combined.csv" "$1/combined.csv"
    cmp "$dest/short.csv" "$1/short.csv"
fi
python3 research/full/subset.py | diff - benchmarks/relative_full/subset.in
python3 research/rank/screen_report.py
python3 research/full/solo.py compare
python3 research/full/solo.py long
for study in learned rank korf subset fresh random5; do
    python3 research/full/analyze.py "$study"
done
python3 research/full/consistency.py
