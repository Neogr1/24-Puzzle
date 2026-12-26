#!/bin/bash
set -euo pipefail
python3 test.py /tmp/v8 first 7 p11 4.7 0 11
python3 test.py /tmp/v8 random48 7 random816401 4.7 0 11
python3 test.py /tmp/v8 second 7 p9_10 4.7 0 11
python3 audit.py > summary.txt
