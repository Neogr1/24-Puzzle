#!/bin/bash
set -euo pipefail
mkdir -p pdb
compile(){ g++ -std=c++20 -march=native -O3 "$@"; }
compile -fopenmp build.cpp -o /tmp/build12
OMP_NUM_THREADS=7 /tmp/build12 2>build.log
compile pack.cpp -o /tmp/pack12
/tmp/pack12
sha256sum -c pdb.sha256
python3 generate.py
python3 opportunity.py
python3 adaptive.py
compile ../v11/v11.cpp -o /tmp/v11mem
compile v12.cpp -o /tmp/v12
compile opportunity.cpp -o /tmp/select12
compile -DTWO_BIT opportunity.cpp -o /tmp/packed12
compile -DTWO_BIT adaptive.cpp -o /tmp/adaptive12
compile -DTWO_BIT probe.cc -o /tmp/probe12
compile -DTWO_BIT dynamic.cc -o /tmp/dynamic12
python3 probe.py > probe.log
python3 dynamic.py > dynamic.log
if [[ ${1:-audit} == audit ]]; then python3 audit.py; exit; fi
compile -DVERIFY v12.cpp -o /tmp/check12
for m in 14 41; do taskset -c 8 python3 validate.py "$m"; done > verify.log
compile -DTWO_BIT -DVERIFY opportunity.cpp -o /tmp/check12
for m in 11 41 641; do taskset -c 8 python3 validate.py "$m"; done > verify-packed.log
python3 evaluate.py /tmp/v12 screen 7 dev 1.10 0 10 11 14 21 23 31 41 111 121 131 141 > screen.log
python3 evaluate.py /tmp/select12 select 7 dev2 1.32 0 412 414 422 441 512 521 541 612 641 > select.log
python3 evaluate.py /tmp/packed12 public41 7 p11 4.70 0 11 641 > public41.log
python3 evaluate.py /tmp/packed12 random48 7 random845723 4.70 0 641 > random48.log
python3 evaluate.py /tmp/adaptive12 adaptive32 7 dev2 1.32 0 551 553 651 653 > adaptive32.log
python3 evaluate.py /tmp/adaptive12 dynamic48 7 random275918 4.70 0 551 > dynamic48.log
python3 audit.py
