#!/bin/bash
set -eu
g++ -O3 -march=native -std=c++20 mine.cpp -o /tmp/mine18
for j in {0..8};do taskset -c "$j" /tmp/mine18 "$j" 130000 < ../v9/strong.txt & done
wait
