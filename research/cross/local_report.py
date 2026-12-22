"""Separate CPU check on the selected development boards with no label passed to C++."""
from selection import selected
from narrow_inputs import subset
from inputs import ROOT,all_inputs
from analyze import load,dump
from report_data import compare
from pathlib import Path
import sys
compact=sys.argv[1:2]==['--compact']
if compact:sys.argv.pop(1)
file=ROOT/'benchmarks/relative_cross'/('local44.csv' if compact else 'local35.csv')
cases={i:(-1,b) for i,upper,*b in (subset() if compact else selected())}
assert len(cases)==(44 if compact else 35)
arms=[24,25] if compact else [23,24]
raw=load(list(map(Path,sys.argv[1:])) or [file],cases,arms)
if len(sys.argv)>1:dump([p[m] for p in raw.values() for m in arms],file)
for i,k,*b in all_inputs():
    if i in raw:
        for m in arms:
            r=raw[i][m]
            assert int(r['lower'])<=k<=int(r['length']) and (int(r['length'])-k)%2==0
            r['opt']=str(k)
compare('selected35',{i:p for i,p in raw.items() if i<=496},arms)
if compact:compare('selected9',{i:p for i,p in raw.items() if i>1000},arms)
