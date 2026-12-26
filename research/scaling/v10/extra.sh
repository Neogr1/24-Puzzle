#!/bin/bash
set -eu
python3 restart.py
g++ -std=c++20 -march=native -O3 restart.cpp -o /tmp/restart
python3 bench10.py /tmp/restart restart 7 dev2 4.70 0 11 22 23 24 42 46
python3 halves.py
python3 packed.py
g++ -std=c++20 -march=native -O3 -DVERIFY packed.cpp -o /tmp/check10
taskset -c 8 python3 validate.py 0
python3 fixed.py
for mode in plain tag; do
    g++ -std=c++20 -march=native -O3 "$mode.cpp" -o /tmp/"$mode"
done
python3 speed.py go
