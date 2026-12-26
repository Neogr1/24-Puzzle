#!/bin/bash
set -eu
python3 slim.py
for i in orig slim skip;do g++ -O3 -std=c++20 -march=native "$i.cpp" -o /tmp/"$i" & done
wait
python3 mem.py measured orig slim skip > measured.log
