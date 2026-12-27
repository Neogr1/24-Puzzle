#!/bin/bash
set -euo pipefail
python3 perturb.py
g++ -O3 -std=c++20 -march=native extra.cpp -o /tmp/extra19
pids=()
for i in {0..7};do
  taskset -c $i /tmp/extra19 $i 256 <../v9/strong.txt 2>/tmp/extra-run19-$i &
  pids+=($!)
done
for pid in "${pids[@]}";do wait "$pid";done
