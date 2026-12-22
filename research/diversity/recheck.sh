#!/usr/bin/env bash
# Run from the repository root with an unoptimized Python interpreter.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1
python3 research/diversity/select_misses.py | diff - benchmarks/relative_diversity/localmiss.in
python3 research/diversity/probes.py
python3 research/diversity/probes.py --advanced
python3 research/diversity/report.py
python3 research/neighbors/report.py
python3 research/neighbors/check_run.py
python3 research/diversity/residuals.py
python3 research/neighbors/check_rescue.py
