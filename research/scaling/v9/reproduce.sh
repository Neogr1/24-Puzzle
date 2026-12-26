#!/bin/bash
# Execute in research/scaling/v9 in a disposable checkout. Replaces logs.
set -euo pipefail
g++ -std=c++20 -O3 -march=native ../v8/v8.cpp -o /tmp/v8
g++ -std=c++20 -O3 -march=native -DVERIFY v9.cpp -o /tmp/check9
taskset -c 8 python3 validate.py 63 > verify.log
bash final.sh
g++ -std=c++20 -march=native -O3 bridge.cpp -o /tmp/join
python3 bridge.py run p11 p9_10 > joined.log
python3 audit.py > summary.log
python3 paired.py > paired.log
python3 test9.py /tmp/v9 p0_1_2 7 p0_1_2 4.7 0 63
python3 replication.py > replication.log
taskset -c 8 python3 control.py run > control.log
