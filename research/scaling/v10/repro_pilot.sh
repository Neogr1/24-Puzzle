#!/bin/bash
# In a disposable checkout of research/scaling/v10.
set -eu
build(){
    python3 "$1.py"
    g++ -O3 -march=native -std=c++20 "$1.cpp" -o "/tmp/$1"
}
python3 common.py
g++ -O3 -march=native -std=c++20 base.cpp -o /tmp/base
python3 bench10.py /tmp/base stages 7 p4_6 1.85 0
python3 stage.py
bash train.sh
build wall
python3 bench10.py /tmp/wall wall 7 dev 1.25 0 1 2 3 11 21 31 23 101 121 201 321
build dual
python3 bench10.py /tmp/dual dual 7 dev 1.06 0 11 12 13 14 15 16 17 18 19 21 22
build diverse
python3 bench10.py /tmp/diverse diverse 7 dev 1.10 0 2 4 12 14 22 24 32 34 44 52 54
build race
python3 bench10.py /tmp/race race 7 dev2 1.45 0 10 2 3 4 5 12 13 22 23 103 113
build rush
python3 bench10.py /tmp/rush rush 7 short 4.7 0 1 3 5 7 13 23
build ladder
python3 scout.py
