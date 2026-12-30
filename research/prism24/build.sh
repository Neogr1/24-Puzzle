#!/bin/bash
set -e
cp research/recover24/fit3.txt .
python3 research/recover24/byte.py
python3 research/recover24/insert.py
python3 research/relay/build.py
python3 research/fork24/make.py
python3 research/vector24/build.py
python3 research/prism24/generate.py
g++ -std=c++20 -O3 -march=native -Iexperiment/src experiment/research/relay/engine.cpp -o prism -lz
python3 research/prism24/window.py
g++ -std=c++20 -O3 -march=native -Iexperiment/src experiment/research/relay/windowed.cpp -o wengine -lz
