#!/usr/bin/env python3
"""Extra accounting for standalone bidirectional pilot; quality replay via score_quality."""
import csv,re,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
base=load_rows(root,'warm2',cases)
print('| Mode | W/T/L vs Warm2 | Both solved | Mean reverse h | Forward exp | Reverse exp | Legal/exp | Nonreverse/exp | Enqueued/exp | Meetings | F/B cap cases |')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
for mode in ('bidir_lc','bidir_pdb'):
    other=load_rows(root,mode,cases);wins=ties=losses=both=0
    for k,x in base.items():
        y=other[k]
        if x['found'] and y['found']:both+=1
        a=x['length'] if x['found'] else float('inf');b=y['length'] if y['found'] else float('inf')
        wins+=b<a;ties+=b==a;losses+=b>a
    rows=[]
    for f in root.glob('*.csv'):
        if re.fullmatch(mode+r'_\d+\.csv',f.name):
            with f.open(newline='') as h:rows.extend(csv.DictReader(h))
    fields=('expanded','forward_expanded','reverse_expanded','legal','inverse','duplicate','bound','enqueued','meetings','forward_cap','reverse_cap','reverse_root_h','forward_root_h')
    totals=dict.fromkeys(fields,0)
    for r in rows:
        v={k:int(r[k]) for k in fields}
        if min(v.values())<0 or v['expanded']!=v['forward_expanded']+v['reverse_expanded'] or v['legal']!=sum(v[k] for k in ('inverse','duplicate','bound','enqueued')) or not 2*v['expanded']<=v['legal']<=4*v['expanded'] or v['inverse']>v['expanded'] or v['forward_cap'] not in (0,1) or v['reverse_cap'] not in (0,1):raise ValueError('bidirectional accounting')
        if int(r['lower'])!=max(v['forward_root_h'],v['reverse_root_h']):raise ValueError('bad root bound')
        for k in fields:totals[k]+=v[k]
    n=len(rows);e=max(1,totals['expanded'])
    print(f"| {mode} | {wins}/{ties}/{losses} | {both} | {totals['reverse_root_h']/n:.4f} | {totals['forward_expanded']} | {totals['reverse_expanded']} | {totals['legal']/e:.4f} | {(totals['legal']-totals['inverse'])/e:.4f} | {totals['enqueued']/e:.4f} | {totals['meetings']} | {totals['forward_cap']}/{totals['reverse_cap']} |")
