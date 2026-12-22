"""Descriptive follow-up only. Freeze upper bounds using the local solver output."""
import csv
from pathlib import Path
base=Path(__file__).resolve().parents[2]/'benchmarks'
boards={int(i):b for i,k,*b in (l.split() for l in (base/'deepcubea496.txt').read_text().splitlines() if l.strip() and not l.startswith('#'))}
for r in csv.DictReader(open(base/'relative_full/long.csv')):
    if r['length']!=r['opt']:print(r['case'],r['length'],*boards[int(r['case'])])
