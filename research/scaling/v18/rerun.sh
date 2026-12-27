#!/bin/bash
set -euo pipefail
compile(){ g++ -O3 -std=c++20 -march=native "$@"; }
python3 split.py >split.log
compile ../v15/cache.cpp -o /tmp/base
if [[ ${RETRAIN:-0} == 1 ]];then
    bash mine.sh
    python3 train_counts.py >counts.log
    compile train.cpp -o /tmp/train18
    for i in 0 1 2;do /tmp/train18 "$i" "$i" >train$i.log;done
fi
python3 pack.py
python3 build.py
python3 family.py
python3 pivot.py
compile fixedrich.cpp -o /tmp/fixedR
compile fixedfamily.cpp -o /tmp/fixedF
compile fixedpivot.cpp -o /tmp/fixedP
python3 bench.py /tmp/fixedR screen dev 1.5 0 1 2 4 12 14 22 24 31 32 34 36 >screen.log
python3 bench.py /tmp/fixedR tune test 2.5 0 14 31 32 132 232 >tune.log
python3 bench.py /tmp/fixedF spread dev 1.5 0 2 6 12 16 22 26 32 36 42 46 >spread.log
python3 bench.py /tmp/fixedF refine test 2.5 0 14 16 18 116 216 >refine.log
python3 bench.py /tmp/fixedP turn dev 1.5 0 3 6 9 12 14 18 22 24 28 34 >turn.log
python3 diag.py >diag.log
python3 bench.py /tmp/fixedR confirm confirm 3 0 31 >confirm.log
python3 pool.py
compile fixedpool.cpp -o /tmp/fixedB
python3 bench.py /tmp/fixedB pool dev 1.5 0 10 12 15 20 22 25 32 42 45 52 >pool.log
compile rich.cpp -o /tmp/rich
python3 bench.py /tmp/fixedR matched final 3 0 31 >matched.log
python3 bench.py /tmp/rich final final 4.70 0 31 >final.log
compile -DVERIFY rich.cpp -o /tmp/verify18
taskset -c 8 python3 validate.py 32 >verify.log
taskset -c 8 python3 validate.py 31 >verify31.log
python3 overview.py >overview.log
python3 audit.py >audit.log
python3 tails.py >tails.log
python3 equiv.py >equiv.log
python3 ceiling.py >ceiling.log
