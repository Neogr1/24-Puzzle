#!/bin/bash
set -eu
python3 common.py
python3 release.py
g++ -std=c++20 -O3 -march=native base.cpp -o /tmp/base
g++ -std=c++20 -O3 -march=native v10.cpp -o /tmp/v10
g++ -std=c++20 -O3 -march=native -DVERIFY v10.cpp -o /tmp/check10
taskset -c 8 python3 validate.py 5 > verify.log
for tag in p3_5 random531029;do
    python3 bench10.py /tmp/v10 "$tag" 7 "$tag" 4.7 0 5
done
python3 analyze.py p3_5 random531029 > final.log
python3 ablation.py go > ablation.log
