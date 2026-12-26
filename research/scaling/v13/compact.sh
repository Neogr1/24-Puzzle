#!/bin/bash
set -eu
python3 compact.py
g++ -std=c++20 -O3 -march=native pack.cpp -o /tmp/pack13
/tmp/pack13 > pack.log
g++ -std=c++20 -O3 -march=native -DTWO_BIT verify.cc -o /tmp/verify13
/tmp/verify13 > verify.log
g++ -std=c++20 -O3 -march=native -DTWO_BIT compact.cpp -o /tmp/compact13
