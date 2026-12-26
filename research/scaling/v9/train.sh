#!/bin/bash
set -eu
g++ -std=c++20 -march=native -O3 ../v8/teacher.cpp -o /tmp/teach9
for i in {0..7}; do
  taskset -c "$i" /tmp/teach9 7 2 "$((i+29))" "$i" < strong.txt &
done
wait
python3 blend.py
