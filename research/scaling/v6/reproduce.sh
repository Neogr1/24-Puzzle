#!/bin/bash
# Run in research/scaling/v6 in a disposable checkout. Existing logs will be overwritten.
set -euo pipefail
ref=${1:-/tmp/deep}
compile() { g++ -std=c++20 -O3 -march=native "$@"; }
if [[ "${TRAIN:-0}" == 1 ]]; then
    compile average.cpp -o /tmp/average
    for w in 6 7; do
        for a in 0 3; do
            for i in 0 1; do
                /tmp/average "$w" "$a" "$i" < "../v5/second$w.txt"
            done
        done
    done
    python3 combine.py
fi
compile -DVERIFY solver.cpp -o /tmp/validate
python3 validate.py 106
compile solver.cpp -o /tmp/search
for w in 7 6; do
    python3 public.py "$ref" "$w" 9 0 106
    python3 stats6.py "$w" split9
done
python3 public.py "$ref" 7 10 0 106
python3 stats6.py 7 split9 split10
python3 audit.py "$ref"
python3 repeat.py "$ref"
