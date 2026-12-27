#!/bin/bash
set -euo pipefail
g++ -O3 -march=native -std=c++20 v17.cpp -o /tmp/v17
python3 bench.py /tmp/fixedV matched final 3 0 3 >matched.log
python3 bench.py /tmp/v17 final final 4.70 0 3 >final.log
