#!/usr/bin/env python3
"""Compare incumbent lengths at fixed elapsed times, never using future solutions."""
import argparse,csv,statistics,math
from pathlib import Path
TIMES=(.1,.5,1.,2.,5.,10.,20.,30.)
FIELDS=('100ms','500ms','1s','2s','5s','10s','20s','30s')
def audit(r):
    l=int(r['length']); fl=int(r['first_solution_length']);d=int(r['known_optimal'])
    ft=float(r['first_solution_seconds']);bt=float(r['best_solution_seconds'])
    if r['found']!='1' or not (math.isfinite(ft) and math.isfinite(bt) and 0<=ft<=bt and 0<=l<=fl):
        raise ValueError('invalid incumbent')
    vals=[int(r['best_at_'+f]) for f in FIELDS]
    prev=-1
    # CSV time is rounded to microseconds; allow ambiguity only at the boundary.
    for t,v in zip(TIMES,vals):
        if v < -1 or (prev>=0 and (v<0 or v>prev)):
            raise ValueError('nonmonotone checkpoint')
        if v>=0 and (not l<=v<=fl or (v-l)%2 or (d>=0 and v<d)):
            raise ValueError('invalid checkpoint length')
        if (ft>t+1e-6 and v>=0) or (ft<t-1e-6 and v<0):
            raise ValueError('first time mismatch')
        if bt<t-1e-6 and v!=l:
            raise ValueError('best time mismatch')
        if bt>t+1e-6 and v==l:
            raise ValueError('future best leak')
        prev=v
    return vals,d
def summarize(root,mode,count):
    rows={}
    for p in sorted(root.glob(mode+'_*.csv')):
        with p.open(newline='') as f:
            for r in csv.DictReader(f):
                k=int(r['case'])
                if k in rows:raise ValueError('duplicate case')
                rows[k]=r
    if len(rows)!=count:raise ValueError('coverage')
    pairs=[audit(r) for r in rows.values()]
    known=all(d>=0 for _,d in pairs)
    out=[]
    for i,t in enumerate(TIMES):
        solved=[(v[i],d) for v,d in pairs if v[i]>=0]
        lengths=[l for l,_ in solved]
        extra=[l-d for l,d in solved] if known else []
        out.append(dict(mode=mode,seconds=t,cases=count,solved=len(solved),exact=sum(e==0 for e in extra) if known else '',mean_length=statistics.mean(lengths) if lengths else '',mean_extra=statistics.mean(extra) if extra else '',worst_extra=max(extra) if extra else ''))
    return out
def main():
    p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('--count',type=int,required=True);p.add_argument('--modes',nargs='+',required=True);a=p.parse_args()
    rows=[r for m in a.modes for r in summarize(a.root,m,a.count)]
    w=csv.DictWriter(__import__('sys').stdout,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
if __name__=='__main__':main()
