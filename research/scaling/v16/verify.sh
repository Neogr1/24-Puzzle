#!/bin/bash
set -eu
g++ -march=native -std=c++20 -DVERIFY -O3 v16.cpp -o /tmp/verify16
for x in 5 104; do python3 validate.py "$x"; done > verify.log
g++ -march=native -std=c++20 -O3 fixedv16.cpp -o /tmp/fixed16
