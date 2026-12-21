"""Fixed 42 public boards, skipping both earlier pilots. No filtering for errors."""
from pathlib import Path
import random
d=Path(__file__).resolve().parents[2]/'benchmarks'
skip={int(s.split()[0]) for name in ['pilot.in','quick.in'] for s in open(d/'relative_phase'/name)}
rows=[s.strip() for s in open(d/'deepcubea496.txt') if s.strip() and not s.startswith('#') and int(s.split()[0]) not in skip]
assert len(rows)==380
print(*random.Random(2026122205).sample(rows,42),sep='\n')
