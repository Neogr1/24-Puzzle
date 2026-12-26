#!/bin/bash
set -eu
python3 speed.py
for i in base cache core;do
    g++ -std=c++20 -march=native -O3 fixed$i.cpp -o /tmp/fixed$i &
done
wait
python3 perf.py
