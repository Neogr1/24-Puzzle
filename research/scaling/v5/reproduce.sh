#!/bin/bash
# Run from research/scaling/v5 in a scratch checkout. Requires the pinned reference repo.
set -euo pipefail
ref=${1:-/tmp/deep}
compile() {
    g++ -std=c++20 -march=native -O3 "$1" -o "/tmp/$2"
}
compile ../v4/mix.cpp mix
# Reuse the frozen training examples unless explicitly regenerating them.
if [[ "${REGENERATE:-0}" = 1 ]];then
    python3 data.py run
fi
compile learn.cpp learn
python3 phases.py
compile phasefit.cpp phasefit
train_tables() {
    local prefix=$1 dir=$2
    mkdir -p "$dir"
    for w in 6 7; do
        (cd "$dir" && /tmp/learn "$w") < "${prefix}${w}.txt"
        (cd "$dir" && /tmp/phasefit "$w" 1) < "${prefix}${w}.txt"
    done
}
train_tables train .
python3 build.py
python3 schedule.py
python3 ensemble.py
python3 freeze.py
compile solver.cpp solver
g++ -std=c++20 -O3 -march=native -DVERIFY solver.cpp -o /tmp/check5
python3 check.py
python3 evaluate.py mix "$ref"
python3 evaluate.py solver "$ref"
python3 measure.py first "$ref"
python3 confirm.py run "$ref"
python3 measure.py all "$ref" | tee summary.txt
python3 witness.py run "$ref"
if [[ "${REGENERATE:-0}" = 1 ]];then
    python3 improve.py run
fi
train_tables second refined
python3 student.py
python3 choose.py
compile next.cpp next
python3 matched.py run "$ref" | tee matched.txt
python3 retest.py run "$ref" | tee retest.txt
