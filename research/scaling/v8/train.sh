#!/bin/bash
# From research/scaling/v8 in a scratch checkout with Python, numpy, sklearn and g++.
set -euo pipefail
python3 teacher.py
g++ -O3 -march=native -std=c++20 teacher.cpp -o /tmp/teacher
for i in {0..7}; do
    /tmp/teacher 7 2 "$i" "$i" < ../v5/second7.txt &
done
wait
python3 mix.py 7
python3 samples.py
g++ -O3 -march=native -std=c++20 collect.cpp -o /tmp/collect
for i in {0..7};do
    /tmp/collect "$i" < ../v5/second7.txt > "/tmp/group$i" &
done
wait
cat /tmp/group{0..7} > training.csv
OPENBLAS_NUM_THREADS=1 python3 forecast.py
sha256sum -c training.sha256
