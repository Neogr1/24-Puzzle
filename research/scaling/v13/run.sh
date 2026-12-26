#!/bin/bash
set -euo pipefail
sha256sum pdb/*.bin > hashes.txt
python3 probe.py > probe.log
python3 evaluate.py /tmp/s13 pilot 7 dev 1.25 0 1 2 3 4 > pilot.log
python3 evaluate.py /tmp/s13 paired 7 paired 4.70 0 1 2 > paired.log
python3 audit.py > audit.log
