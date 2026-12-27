#!/bin/bash
set -euo pipefail
compile(){ g++ -O3 -std=c++20 -march=native "$@"; }
python3 split.py >split.log
compile ../v15/cache.cpp -o /tmp/base
python3 build.py
compile fixedreinvest.cpp -o /tmp/fixed17
python3 bench.py /tmp/fixed17 screen dev 1.5 0 9 1 3 5 11 13 21 31 41 51 61 71 >screen.log
python3 bench.py /tmp/fixed17 tune test 2.5 0 1 2 3 4 9 41 >tune.log
python3 probe.py
compile fixedretry.cpp -o /tmp/fixedRetry
python3 bench.py /tmp/fixedRetry probe dev 1.5 0 1 2 3 4 5 6 11 15 21 25 >probe.log
python3 release.py
compile fixedv17.cpp -o /tmp/fixedV
python3 bench.py /tmp/fixedV ablate confirm 3 0 1 2 3 >ablate.log
taskset -c 8 bash verify.sh
python3 measure.py
compile fixedmeasure.cpp -o /tmp/fixedClean
taskset -c 8 python3 shadow.py
python3 marginal.py >marginal.log
bash final.sh
python3 audit.py >audit.log
