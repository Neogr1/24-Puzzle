#!/usr/bin/env bash
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
python3 research/cross/report.py
python3 research/cross/repeat_report.py
python3 research/cross/calib_report.py
python3 research/cross/local_report.py
python3 research/cross/final_report.py
python3 research/cross/narrow_report.py
python3 research/cross/local_report.py --compact
python3 research/cross/compact_report.py
python3 research/cross/check_summary.py
python3 research/cross/prefix.py
