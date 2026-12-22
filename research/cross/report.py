"""Reconstruct paired statistics from stored CSVs and replay each path."""
from inputs import all_inputs,ROOT
from analyze import load,dump
from report_data import compare
from pathlib import Path
import sys
out=ROOT/'benchmarks/relative_cross'
arms=[19,21,22,23]
inputs={i:(k,b)for i,k,*b in all_inputs()}
assert len(inputs)==960
sources=[out/f'run_{m}.csv' for m in arms]
if len(sys.argv)>1:sources=[Path(sys.argv[1])/'cross.csv']
raw=load(sources,inputs,arms)
if len(sys.argv)>1:
    for m in arms:dump([p[m] for p in raw.values()],out/f'run_{m}.csv')
for name,lo,hi in [('public',1,496),('Korf',1001,1050),('random254',4001,5160),('fresh160',6001,6160),('random414',4001,6160),('all',1,6160)]:
    compare(name,{i:p for i,p in raw.items() if lo<=i<=hi},arms)
