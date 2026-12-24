#!/bin/bash
# Optional development sweeps on ../v5/next/input7.csv. Overwrites development logs.
set -euo pipefail
build(){ g++ -std=c++20 -O3 -march=native "$@"; }
trial(){ build "$1.cpp" -o /tmp/search7; shift; python3 run.py 7 "$@"; }
python3 diversity.py
trial div 24 .88 diversity 0 1 2 3 4 5 6 7 9
build -DDIAG div.cpp -o /tmp/diag7
for i in base 2 4 9;do
    a=$i; if [[ $i == base ]];then a=0;fi
    awk -F, 'NR>=2&&NR<=25{print $1,1,$2}' ../v5/next/input7.csv |/tmp/diag7 7 .18 "$a" >/dev/null 2> "/tmp/lin$i"
done
python3 diag.py
python3 train.py
build line.cpp -o /tmp/line
for k in 1 2 3 4;do
    for a in 0 3;do /tmp/line 7 "$a" 0 "$k" < ../v5/second7.txt;done
done
python3 merge.py 7 1 2 3 4
python3 lanes.py
trial lanes 24 1.12 lanes 0 6 10 20 30 40 16 26 36 46
python3 contour.py
trial contour 16 .86 contour 0 1 2 3 4 5 6 7 8 9 10 12 14 17 19
python3 splice.py
trial splice 24 1.22 splice 0 1 2 3 4 5 6 7 8 9 12 15 22 32 42
python3 fast.py
python3 shift.py
trial shift 24 .59 shift 0 100 200 300 400 500 600 700 800 900 1000 1100 1200 1300 1400
python3 zip.py
trial zip 24 1.23 zip 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17
python3 candidate.py
