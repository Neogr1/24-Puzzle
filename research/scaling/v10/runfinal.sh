#!/bin/bash
# Optional full workflow in a disposable checkout. Only final.sh is needed to benchmark v10.
set -eu
bash repro_pilot.sh
bash runpilot.sh
g++ -std=c++20 -O3 -march=native -DVERIFY staged.cpp -o /tmp/check10
taskset -c 8 python3 validate.py 20 > verify20.log
bash extra.sh
python3 clean.py go > clean.log
python3 refine.py
g++ -std=c++20 -O3 -march=native refine.cpp -o /tmp/refine
python3 tails.py go
bash final.sh
