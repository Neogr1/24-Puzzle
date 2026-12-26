#!/bin/bash
set -euo pipefail
g++ -std=c++20 -O3 -march=native v9.cpp -o /tmp/v9
for set in p11 p9_10 random345681; do
    python3 test9.py /tmp/v9 "$set" 7 "$set" 4.7 0 63
done
