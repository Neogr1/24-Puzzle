#!/bin/bash
# Start at a clean repository root with db/ populated as in recover24.
set -euo pipefail
R=research/relay
test ! -e prior.cfg
cp research/recover24/fit3.txt .
cp "$R"/*.cfg .
python3 research/recover24/byte.py
python3 research/recover24/insert.py
python3 "$R/build.py"
python3 "$R/inputs.py"
awk '$1==10043||$1==20227' hard.in >tight.in
cat focus.in >>tight.in
compile(){ g++ -O3 -march=native -std=c++20 -Iexperiment/src "experiment/$R/$1.cpp" -lz -o "$2"; }
compile lab lab
compile driver relay
./lab 2>lab.log <<'EOF'
focus trace trace
hard sweep screen
hard turn turn
tight focuswide target
hard mask mask
EOF
{ echo 'hard local braid';cat "$R/schedule.txt";echo "hard sync sync"; } | ./relay 2>relay.log
python3 "$R/assess.py" combine >report.log
python3 "$R/check_extra.py" prep
python3 "$R/repeat.py" prep
{ echo "challenge challenge challenge";echo "pub follow follow";cat "$R/repeat.txt"; } | ./relay 2>challenge.log
python3 "$R/check_extra.py" combine >>report.log
python3 "$R/repeat.py" combine >>report.log
