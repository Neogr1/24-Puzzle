#!/bin/bash
# Run after reproduce.sh to repeat short screens. The resulting timings will vary.
set -euo pipefail
for w in 6 7;do
    /tmp/phasefit "$w" 2 < "train$w.txt"
    /tmp/phasefit "$w" 3 < "train$w.txt"
done
screen() {
    g++ -std=c++20 -O3 -march=native "$1.cpp" -o /tmp/pilot5
    python3 -c "from pilot5 import experiment;experiment('$2',list(range($3)),$4,$5)"
}
screen pilot dev 9 .6 16
screen plans plans 9 1.18 12
screen ensemble ens 9 .82 12
python3 screen2.py
screen interp retrain 11 .78 12
python3 collect.py
