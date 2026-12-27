#!/bin/bash
set -euo pipefail
python3 border.py
g++ -O3 -std=c++20 -march=native border.cpp -o /tmp/border19
pids=()
for i in {0..7};do
  taskset -c $i /tmp/border19 $i 224 <../v9/strong.txt 2>/tmp/border-run19-$i &
  pids+=($!)
done
for pid in "${pids[@]}";do wait "$pid";done
