#!/bin/bash
# Rebuild the development screens in a disposable checkout. train.sh supplies mix tables.
set -euo pipefail
compile(){ g++ -std=c++20 -O3 -march=native "$1.cpp" -o "/tmp/$1"; }
g++ -O3 -march=native -std=c++20 ../v7/v7.cpp -o /tmp/v7
python3 population.py
compile pop
python3 test.py /tmp/pop pop 7 dev .84 0 1 2 3 4 5 6 7 8 11 12 14 16
compile rival
python3 test.py /tmp/rival rival 7 dev .79 0 1 2 3 4 5 6 7 8 9 11 14 15
python3 anneal.py
compile anneal
python3 test.py /tmp/anneal anneal 7 dev .94 0 1 2 3 4 5 6 7 10 11 12 14 16
python3 predict.py
compile predict
python3 test.py /tmp/predict predict 7 dev 1.1 0 1 2 3 4 5 6 7 8 9 100 120 121 124 127 220
python3 limit.py
compile limit
python3 test.py /tmp/limit limits 7 dev 1.25 0 20 1020 2020 3020 4020 5020 6020 7020 8020 2121 3121 4121 6121
python3 schedule.py
compile schedule
python3 test.py /tmp/schedule cadence 7 dev2 1.35 0 4121 5121 8121 14121 24121 34121 44121 54121 64121 85020 5020
python3 speed.py
compile speed
python3 test.py /tmp/speed five 7 short 4.70 0 4121 5121 24121 8121
python3 cycles.py
compile cycles
python3 test.py /tmp/cycles cycles 7 short 4.70 0 1 2 5 8 10 11 12
python3 release.py
