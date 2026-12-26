#!/bin/bash
set -eu
python3 staged.py
bash profile.sh base 0
bash profile.sh staged 22
python3 match.py /tmp/stagedp preview 7 short 4.7 0 20 21 23 26 27 120
