#!/bin/bash
set -euo pipefail
compile(){ g++ -O3 -std=c++20 -march=native "$@"; }
python3 split.py >split.log
python3 generate.py
if [[ ${RETRAIN:-0} == 1 ]];then
    bash collect.sh
    python3 labels.py >labels.log
    bash extra.sh
    python3 extra_labels.py >extra_labels.log
    compile train.cpp -o /tmp/train19
    for i in {0..4};do /tmp/train19 "$i" >train$i.log;done
    bash border.sh
    python3 edgefit.py
    compile edge.cpp -o /tmp/edge19
    for i in {5..8};do /tmp/edge19 "$i" >train$i.log;done
fi
compile ../v15/cache.cpp -o /tmp/base
python3 build.py
compile fixedvalue.cpp -o /tmp/fixed19
compile value.cpp -o /tmp/v19
compile -DVERIFY value.cpp -o /tmp/verify19
python3 bench.py /tmp/fixed19 screen dev 1.5 0 2 4 8 11 12 14 22 24 32 34 42 44 >screen.log
python3 bench.py /tmp/fixed19 border dev 1.5 0 21 51 52 54 61 62 64 71 72 74 81 82 >border.log
python3 bench.py /tmp/fixed19 tune test 2.5 0 32 61 72 232 261 272 281 >tune.log
python3 bench.py /tmp/fixed19 confirm confirm 3 0 72 >confirm.log
python3 rerank.py
compile fixedmargin.cpp -o /tmp/fixedM19
python3 bench.py /tmp/fixedM19 margin dev 1.5 0 16 23 26 33 36 46 56 >margin.log
python3 bench.py /tmp/fixed19 matched final 3 0 72 >matched.log
python3 bench.py /tmp/v19 final final 4.70 0 72 >final.log
taskset -c 8 python3 validate.py 72 >verify.log
if [[ ${RETRAIN:-0} == 1 ]];then
    python3 diagnose.py >diagnose.log
fi
bash transfer.sh
python3 audit.py >audit.log
