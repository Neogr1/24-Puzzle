#!/bin/bash
set -euo pipefail
python3 make.py
python3 choose.py
python3 fixed.py
compile(){ g++ -O3 -march=native -std=c++20 "$@"; }
compile ../v11/v11.cpp -o /tmp/v11mem
compile reuse.cpp -o /tmp/r14
compile choose.cpp -o /tmp/c14
compile fixed.cpp -o /tmp/fixed14
python3 evaluate.py /tmp/r14 screen 7 dev 1.21 0 1 2 3 4 5 6 7 >screen.log
python3 evaluate.py /tmp/c14 choose 7 dev 1.20 0 1 2 3 4 5 6 7 8 10 11 12 13 14 25 26 >choose.log
python3 evaluate.py /tmp/fixed14 fixed 7 dev2 2.00 0 1 2 3 6 10 >fixed.log
python3 evaluate.py /tmp/c14 paired 7 paired 4.70 0 1 >paired.log
python3 evaluate.py /tmp/fixed14 hard 7 hard 3 0 6 10 >hard.log
python3 audit.py > audit.log
