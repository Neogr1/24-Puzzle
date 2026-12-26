#!/bin/bash
# Run in research/scaling/v8 from a disposable checkout. Logs are replaced.
set -euo pipefail
# /tmp/deep contains the fixed reference data/ and results/ directories.
g++ -std=c++20 -O3 -march=native ../v7/v7.cpp -o /tmp/v7
g++ -std=c++20 -O3 -march=native v8.cpp -o /tmp/v8
g++ -std=c++20 -O3 -march=native -DVERIFY v8.cpp -o /tmp/check8
python3 validate.py 11
bash final.sh
python3 ablate.py
python3 assess.py > ablation.txt
python3 more.py run > more.log
python3 resume.py > extended.log
python3 resume.py second > extended2.log
python3 extended.py > combined.log
python3 repeat.py > repeat.log
