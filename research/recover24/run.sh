#!/bin/bash
# Run from a clean repository root. Uses logical CPUs 0 through 7.
set -euo pipefail
R=research/recover24
compile(){ g++ -O3 -march=native -std=c++20 -Isrc "$1" -lz -o "$2"; }
if [[ ${BUILD_DB:-0} == 1 ]];then
    compile "$R/generate.cpp" gen
    mkdir -p db/6666
    for i in 0 1 2 3 12 17 18 19 22 23;do ./gen "$i";done
fi
python3 "$R/data.py"
python3 "$R/cases.py"
cat dev.in check.in >hard.in
compile "$R/scan.cpp" scan
compile "$R/fit.cpp" fit
compile "$R/runner.cpp" runner
python3 "$R/byte.py"
g++ -O3 -march=native -std=c++20 -Iexperiment/src experiment/$R/runner.cpp -lz -o experiment/runner
./scan <<EOF
train mine 0 256 6 8
dev gaps 1 8192 10 8
check rest 1 8192 10 8
EOF
./fit >fit.log
cp fit6.txt test1.txt
cp fit3.txt test2.txt
cp fit3.txt wide1.txt
cp fit3.txt cross1.txt
./scan <<EOF
dev fit 9 4096 3 8
check test 3 4096 3 8
hard wide 2 8192 6 8
other cross 2 4096 3 8
EOF
python3 "$R/insert.py"
g++ -O3 -march=native -std=c++20 -Iexperiment/src experiment/$R/runner.cpp -lz -o more
python3 "$R/pair.py"
./more <<EOF
left addL 33 8
right addR 33 8
EOF
python3 "$R/collect.py" combine >summary.log
python3 "$R/fresh.py"
python3 "$R/pilot.py" >pilot.log
python3 "$R/fresh.py" combine >fresh.log
python3 "$R/probe.py"
cp fit3.txt probe1.txt
echo 'probe probe 2 4096 3 8' | ./scan
python3 "$R/probe.py" combine >probe.log
