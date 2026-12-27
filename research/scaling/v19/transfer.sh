#!/bin/bash
set -euo pipefail
python3 border.py
g++ -std=c++20 -march=native -O3 transfer.cpp -o /tmp/transfer19
pids=()
for i in {0..7};do
    taskset -c "$i" /tmp/transfer19 "$i" >/tmp/test19-"$i" &
    pids+=($!)
done
for pid in "${pids[@]}";do wait "$pid";done
sort -n /tmp/test19-{0..7} >transfer.dat
python3 transfer.py >transfer.log
