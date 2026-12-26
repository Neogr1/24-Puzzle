#!/bin/bash
# Run on a single available CPU. Only the 384 training boards may be used here.
set -eu
name="$1"
arm="$2"
dir=$(mktemp -d)
opts=(-std=c++20 -O3 -march=native -funroll-loops -fno-semantic-interposition)
g++ "${opts[@]}" -fprofile-generate="$dir" "$name.cpp" -o "/tmp/${name}p"
head -n 8 ../v9/strong.txt | awk '{$NF="";print NR,1,$0}' | "/tmp/${name}p" 7 .39 "$arm" > /dev/null
g++ "${opts[@]}" -fprofile-use="$dir" -fprofile-correction "$name.cpp" -o "/tmp/${name}p"
