#!/bin/bash
# Optional reconstruction of the development runs. Run before reproduce.sh.
set -euo pipefail
ref=${1:-/tmp/deep}
compile() { g++ -std=c++20 -O3 -march=native "$@"; }
python3 fit.py
compile fit.cpp -o /tmp/fit
for arm in {1..7};do /tmp/fit 7 "$arm" < ../v5/second7.txt;done
python3 build.py
compile search.cpp -o /tmp/search
python3 run.py 7 24 .86 screen 0 1 2 3 4 5 6 7
python3 policies.py
compile search.cpp -o /tmp/search
python3 run.py 7 24 1.35 plan 0 3 13 23 33 43 53 63 73 83
python3 augment.py
compile aug.cpp -o /tmp/aug
for k in 1 2 3;do for a in 0 3; do /tmp/aug 7 "$a" "$k" < ../v5/second7.txt;done;done
python3 extend.py
compile extended.cpp -o /tmp/search
python3 run.py 7 24 1.0 shape 0 3 100 103 200 203 300 303
cp search.cpp base.cpp
compile base.cpp -o /tmp/search
python3 public.py "$ref" 7 8 0 3
python3 repair.py
compile repair.cpp -o /tmp/search
python3 run.py 7 24 1.50 repairs 0 3 103 203 303 403 503 603 1503 2503
# The means screen also requires the a4-a7 tables from TRAIN=1.
if [[ -e a7_7.txt ]];then
    python3 run.py 7 24 1.2 means 0 100 103 104 105 106 107
fi
