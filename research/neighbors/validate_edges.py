"""Replay all outputs using only Python's standard library."""
from boards import boards
from validate import validate
from pathlib import Path
import sys
if __name__=='__main__':validate(Path(sys.argv[1]),True,boards)
