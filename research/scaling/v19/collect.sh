#!/bin/bash
set -euo pipefail
python3 generate.py
g++ -O3 -std=c++20 -march=native collect.cpp -o /tmp/collect19
pids=()
for i in {0..7};do
  taskset -c $i /tmp/collect19 $i 384 <../v9/strong.txt 2>/tmp/run19-$i &
  pids+=($!)
done
for pid in "${pids[@]}";do wait "$pid";done
