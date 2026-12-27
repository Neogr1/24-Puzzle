#!/bin/bash
set -euo pipefail
R=research/recover24
python3 - "$R" <<'PY'
import sys
import os
from pathlib import Path
folder=Path(sys.argv[1]).resolve()
sys.path.insert(0,str(folder))
from collect import inspect,fixed,timed,extra
from cases import db
from fresh import audit
from probe import evaluate
os.chdir(folder)
inspect();fixed();timed();extra();audit();evaluate()
PY
