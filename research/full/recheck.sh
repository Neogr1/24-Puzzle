#!/usr/bin/env bash
# From repository root, after downloading the three workflow archives.
set -euo pipefail
if [[ $# -ne 3 ]]; then
  echo 'Expected three unpacked result directories in this order, reverse, rank, learned' >&2
  exit 2
fi
input=benchmarks/deepcubea496.txt
dest=$(mktemp -d)
trap 'rm -rf "$dest"' EXIT
python3 research/full/score.py "$input" "$1" "$dest/reverse.csv"
python3 research/rank/score.py "$input" "$2" "$dest/rank.csv"
python3 research/full/score.py "$input" "$3" "$dest/learned.csv" 10
cmp "$dest/reverse.csv" "$1/combined.csv"
cmp "$dest/rank.csv" "$2/combined.csv"
cmp "$dest/learned.csv" "$3/combined.csv"
