#!/bin/bash
set -eu
python3 release.py
g++ -std=c++20 -march=native -O3 v10mem.cpp -o /tmp/v10mem &
first=$!
g++ -std=c++20 -march=native -O3 v11.cpp -o /tmp/v11mem &
second=$!
g++ -std=c++20 -march=native -O3 -DVERIFY v11.cpp -o /tmp/check11
wait "$first"
wait "$second"
taskset -c 8 python3 validate.py 5 > verify.log
python3 -u runner.py run > final.log
