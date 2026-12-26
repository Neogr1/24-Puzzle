#!/bin/bash
set -eu
python3 standalone.py
g++ -std=c++20 -march=native -O3 standalone.cpp -o local11
sed 's/"v11.cpp"/"standalone.cpp"/' exhaustive.cc > /tmp/testsolo.cc
g++ -I. -std=c++20 -O2 -march=native /tmp/testsolo.cc -o /tmp/testsolo
/tmp/testsolo > standalone.log
python3 -c 'print(*range(49));print(*range(47),48,47)' | python3 solve.py
python3 smoke.py
