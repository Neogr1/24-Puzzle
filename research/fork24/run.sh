#!/bin/bash
# Run in a clean working copy with the base and blank-specific PDBs installed.
set -euo pipefail
R=research/fork24
cp research/recover24/fit3.txt .
cp "$R"/*.cfg research/relay/selected.cfg .
python3 research/recover24/byte.py
python3 research/recover24/insert.py
python3 research/relay/build.py
python3 "$R/make.py"
python3 "$R/prepare.py"
bash "$R/prep_extra.sh"
g++ -O3 -march=native -std=c++20 -Iexperiment/src experiment/research/relay/fork.cpp -lz -o fork
python3 "$R/run.py"
