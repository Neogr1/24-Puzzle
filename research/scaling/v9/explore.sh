#!/bin/bash
# Run in a disposable checkout after train.sh. Regenerates experiment CSVs.
set -euo pipefail
g++ -std=c++20 -O3 -march=native ../v8/v8.cpp -o /tmp/v8
pilot(){
    local name="$1"
    shift
    python3 "$name.py"
    g++ -std=c++20 -O3 -march=native "$name.cpp" -o "/tmp/$name"
    python3 test9.py "/tmp/$name" "$name" 7 "$@"
}
pilot adapt dev 1.21 0 1 2 3 4 5 6 7 8 9 11 14 16 17
pilot swing dev 1.03 0 1 2 3 4 5 6 7 8 9 12 15 16 17
pilot rank dev 1.21 0 1 2 3 4 5 6 7 8 9 11 14 17
pilot trace dev 1.10 0 1 2 3 4 5 6 7 8 9 11 14 17
pilot cascade dev2 1.45 0 1 2 3 4 5 6 7 8 9 10 11 15 19
pilot memory short 4.7 0 3 4 23 43 63 83 40
pilot splice dev2 1.20 0 3 13 23 33 43 53 63 73 83 93
pilot escape dev 3.1 0 2 5 6 8 11 14 17
