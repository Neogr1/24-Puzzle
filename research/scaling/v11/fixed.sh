#!/bin/bash
set -eu
python3 kernels.py
python3 late.py
for k in old tiny late;do g++ -march=native -std=c++20 -O3 "$k.cpp" -o "/tmp/$k"; done
python3 compare.py compact old tiny > compact.log
python3 compare.py delayed old late > delayed.log
bash build.sh
python3 fuse.py
for k in fuse mini;do g++ -march=native -std=c++20 -O3 "$k.cpp" -o "/tmp/$k";done
python3 mem.py fused skip fuse mini > fused.log
g++ -O2 -march=native -std=c++20 exhaustive.cc -o /tmp/exhaust
/tmp/exhaust > exhaustive.log
python3 audit.py > audit.log
