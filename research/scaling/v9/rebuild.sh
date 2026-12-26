#!/bin/bash
# Rebuild the candidate and its diagnostic curves from the recorded teacher paths.
set -euo pipefail
bash train.sh
for n in adapt cascade memory splice release; do python3 "$n.py"; done
g++ -std=c++20 -O3 -march=native calibrate.cpp -o /tmp/cal
for i in 4 5; do /tmp/cal "$i" < strong.txt > "/tmp/d$i"; done
python3 survey.py > calibration.log
