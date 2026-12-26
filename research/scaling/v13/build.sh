#!/bin/bash
set -euo pipefail
mkdir -p pdb
compile(){ g++ -std=c++20 -march=native -O3 "$@"; }
if [[ ! -f ../v12/pdb/0.2bit ]]; then
  (cd ../v12; mkdir -p pdb; compile -fopenmp build.cpp -o /tmp/build12; OMP_NUM_THREADS=7 /tmp/build12; compile pack.cpp -o /tmp/pack12; /tmp/pack12)
fi
(cd ../v12; grep 2bit pdb.sha256 | sha256sum -c -)
for f in ../v12/pdb/*.2bit;do ln -sf ../"$f" pdb/;done
python3 generate.py
python3 make.py
compile -fopenmp five.cpp -o /tmp/five
OMP_NUM_THREADS=3 /tmp/five 2>build.log
sha256sum -c hashes.txt
compile ../v11/v11.cpp -o /tmp/v11mem
compile -DTWO_BIT solver.cpp -o /tmp/s13
compile -DTWO_BIT probe.cc -o /tmp/probe13
compile -DTWO_BIT interval.cc -o /tmp/interval13
python3 intervals.py > intervals.log
bash compact.sh
taskset -c 8 python3 validate.py 2 > smoke.log
