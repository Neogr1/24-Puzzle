#!/bin/bash
set -e
cp research/recover24/fit3.txt .
python3 research/recover24/byte.py
python3 research/recover24/insert.py
python3 research/relay/build.py
python3 research/fork24/make.py
python3 research/vector24/build.py
python3 research/prism24/generate.py
python3 research/prism24/window.py
python3 research/stream24/build.py
g++ -std=c++20 -O3 -march=native -Iexperiment/src experiment/research/relay/stream.cpp -o stream -lz
