#!/bin/bash
set -euo pipefail
compile(){ g++ -std=c++20 -O3 -march=native "$@"; }
for f in generate space momentum gate adapt release; do python3 "$f.py"; done
for f in switch space momentum gate adapt; do compile fixed"$f".cpp -o /tmp/fixed"$f"; done
compile ../v11/v11.cpp -o /tmp/v11mem
compile v15.cpp -o /tmp/v15
compile probe.cc -o /tmp/probe15
python3 probe.py >probe.log
compile -DVERIFY v15.cpp -o /tmp/verify15
taskset -c 8 python3 validate.py 32 >verify.log
python3 evaluate.py /tmp/fixedswitch switch 7 dev 1.3 0 1 2 3 11 12 13 22 32 42 >switch.log
python3 evaluate.py /tmp/fixedspace space 7 dev 1.3 0 1 2 4 5 12 13 22 25 42 45 51 54 61 64 71 74 >space.log
python3 evaluate.py /tmp/fixedmomentum momentum 7 dev 1.3 0 2 3 6 7 12 13 16 17 22 23 26 27 32 36 >momentum.log
python3 evaluate.py /tmp/fixedgate gate 7 dev2 1.6 0 12 32 100 200 300 400 600 700 800 212 312 1000 2000 3000 >gate.log
python3 evaluate.py /tmp/fixedadapt adapt 7 dev 1.3 0 1 3 6 13 16 22 24 32 34 41 43 56 58 >adapt.log
python3 evaluate.py /tmp/v15 final 7 final 4.70 0 32 >final.log
bash perf.sh > perf.log
python3 report.py >report.log
compile cache.cpp -o /tmp/cache15
compile -DVERIFY cache.cpp -o /tmp/verifycache
taskset -c 8 python3 validate_cache.py 5 >verifycache.log
python3 evaluate.py /tmp/cache15 speed 7 speed 4.70 0 5 >speed.log
python3 audit.py >audit.log
