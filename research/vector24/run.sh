#!/bin/bash
# Run in a disposable checkout with the base 6666 and six blank-specific PDBs.
# This script writes inputs, executables and results into the checkout root.
set -euo pipefail
R=research/vector24
cp research/recover24/fit3.txt .
cp "$R"/*.cfg research/relay/selected.cfg .
python3 research/recover24/byte.py
python3 research/recover24/insert.py
python3 research/relay/build.py
python3 research/fork24/make.py
python3 "$R/build.py"
python3 "$R/guard.py"
for x in prep mix spread blind known; do python3 "$R/$x.py"; done
for x in fork pipe guard; do
    g++ -O3 -march=native -std=c++20 -Iexperiment/src "experiment/research/relay/$x.cpp" -lz -o "$x"
done
./fork < "$R/ab.txt" 2>vab.log
cat "$R/start.txt" "$R/live.txt" | ./pipe 2>vpipe.log
python3 "$R/bounds.py"
./pipe < "$R/final.txt" 2>vfinal.log
python3 "$R/post.py" prep
./guard < "$R/post.txt" 2>vpost.log
python3 "$R/stall.py" prep
./guard < "$R/stall.txt" 2>vstall.log
{ python3 "$R/report.py" combine; python3 "$R/post.py" combine; python3 "$R/stall.py" combine; } | tee vector24.log
