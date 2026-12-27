#!/bin/bash
set -eu
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
name=$1
output=$2
g++ -std=c++20 -O3 -march=native -fprofile-generate="$out" "$name" -o "$output"
python3 -c 'from bench import *; b=source("dev"); [print(i,1,*b[i]) for i in list(b)[:6]]' | "$output" 7 0.35 "${3:-5}" >/dev/null
g++ -std=c++20 -O3 -march=native -fprofile-use="$out" -fprofile-correction -Werror=missing-profile "$name" -o "$output"
