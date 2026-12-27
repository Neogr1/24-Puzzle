#!/bin/bash
set -eu
g++ -std=c++20 -O3 -march=native -DVERIFY v17.cpp -o /tmp/verify17
python3 validate.py 3 >verify.log
python3 bench.py /tmp/fixedV equivalent dev 1.5 0 3 >equivalent.log
