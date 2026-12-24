#!/bin/bash
# Run from research/scaling/v7 in a disposable checkout.
set -euo pipefail
ref=${1:-/tmp/deep}
g++ -std=c++20 -O3 -march=native ../v6/solver.cpp -o /tmp/v6ref
g++ -std=c++20 -O3 -march=native v7.cpp -o /tmp/v7
g++ -std=c++20 -O3 -march=native -DVERIFY v7.cpp -o /tmp/validate
python3 validate.py 13
for t in '7 split11' '6 split11' '7 uniform';do
    python3 bench.py "$ref" $t run
done
python3 trace.py
python3 control.py
python3 summarize.py
python3 replication.py "$ref" run
python3 repeat.py "$ref"
