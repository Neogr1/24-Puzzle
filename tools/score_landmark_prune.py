#!/usr/bin/env python3
import argparse,csv,re
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument("root",type=Path);p.add_argument("--count",type=int,required=True);a=p.parse_args()
print("| Mode | Eligible | Attempts | Prunes | Prune / attempt |")
print("|---|---:|---:|---:|---:|")
for mode,stride in [('component',0),('cover16',16),('cover64',64)]:
    seen=set();tot=[0,0,0]
    for f in sorted(a.root.glob("*.csv")):
        if not re.fullmatch(mode+r'_\d+\.csv',f.name):continue
        with f.open(newline='') as h:
            for r in csv.DictReader(h):
                i=int(r['case']);v=[int(r[k]) for k in ('landmark_eligible','landmark_attempts','landmark_prunes')]
                if i in seen or not 0<=v[2]<=v[1]<=v[0] or (stride==0 and any(v)) or (stride and v[1]>v[0]//stride):raise ValueError('landmark accounting')
                seen.add(i);tot=[x+y for x,y in zip(tot,v)]
    if len(seen)!=a.count:raise ValueError('coverage')
    e,b,c=tot
    print(f'| {mode} | {e} | {b} | {c} | {100*c/max(1,b):.4f}% |')
