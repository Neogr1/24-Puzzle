#!/bin/bash
# Rebuild development pilots in the v4 directory. Outputs are replaced.
set -euo pipefail
export OPENBLAS_NUM_THREADS=4
function pilot_run() {
    g++ -O3 -march=native -std=c++20 "$1.cpp" -o /tmp/v4
    python3 -c "from dev import trial;trial('$2',$3,$4,$5)"
}
python3 design.py
pilot_run engine dev 16 '[0,4,5,6,7,8,9,10,11,12,13,14,15,16,17]' .35
python3 flow.py
pilot_run flow flow 12 'list(range(8))' .75
python3 multi.py
pilot_run multi multi 16 'list(range(8))' 1.1
python3 drift.py
pilot_run drift drift 12 'list(range(8))' 1.2
python3 fit.py > fit.txt
python3 model.py
pilot_run model model 16 'list(range(10))' .58
python3 ranking.py > rank.txt
python3 small.py
pilot_run small small 12 '[0,1,2,3,4,5,6,8]' .68
python3 sym.py
pilot_run sym sym 12 '[0,1,2,3,5,6,7,8]' .74
python3 collect.py
python3 final.py
