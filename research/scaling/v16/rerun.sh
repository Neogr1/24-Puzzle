#!/bin/bash
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
compile(){ g++ -std=c++20 -O3 -march=native "$@"; }
compile ../v15/cache.cpp -o /tmp/base
python3 branch.py
compile fixedbranch.cpp -o /tmp/fixedB
python3 bench.py /tmp/fixedB branch dev 1.5 0 1 3 4 5 6 7 8 11 21 >branch.log
python3 learn.py
compile fixedlearn.cpp -o /tmp/fixedL
python3 collect.py >collect.log
python3 analyze.py >analyze.log
python3 diagnose.py >diagnose.log
if [[ ${1:-stored} == train ]];then python3 fit.py >fit.log;fi
python3 rank.py
compile fixedrank.cpp -o /tmp/fixedR
python3 bench.py /tmp/fixedR rank dev 1.5 0 31 32 33 34 35 36 37 61 62 64 66 >rank.log
python3 bench.py /tmp/fixedR tune test 2.1 0 31 34 36 37 137 1037 2037 3037 4037 >tune.log
taskset -c 8 bash profile.sh ../v15/cache.cpp /tmp/pgo15
taskset -c 8 python3 throughput.py >throughput.log
python3 allocate.py
compile fixedallocate.cpp -o /tmp/fixedA
python3 bench.py /tmp/fixedA alloc test 1.8 0 2 4 6 23 33 44 54 64 74 84 94 104 >alloc.log
python3 fast.py
for x in moves fast base; do compile fixed$x.cpp -o /tmp/fixed$x;done
python3 perf.py >perf.log
python3 checkperf.py >checkperf.log
python3 bench.py /tmp/fixedA confirm confirm 3.00 0 104 >confirm.log
python3 release.py
compile v16.cpp -o /tmp/v16
taskset -c 8 bash verify.sh
python3 bench.py /tmp/v16 final final 4.70 0 5 104 >final.log
python3 bench.py /tmp/fixed16 matched final 3.00 0 104 >matched.log
python3 audit.py >audit.log
python3 paired.py
compile fixedpair.cpp -o /tmp/dual16
python3 counter.py >dual.log
python3 value.py >value.log
