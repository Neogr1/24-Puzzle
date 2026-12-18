#!/usr/bin/env python3
"""Validate cold-run witnesses, censored exact-time and checkpoints."""
import csv, math, statistics, sys
from pathlib import Path
from score_long_hard import replay

if __name__=='__main__':
    root=Path(sys.argv[1]);budget=int(sys.argv[2]);ids=list(map(int,sys.argv[3].split(',')));modes=sys.argv[4].split(',')
    repo=Path(__file__).resolve().parent.parent
    if not (repo/'benchmarks').exists():repo=Path(__file__).resolve().parent
    refs={}
    for l in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if not l or l.startswith('#'):continue
        i,d,*b=map(int,l.split());refs[i]=(d,b)
    rows={}
    for f in root.rglob('*.csv'):
        for r in csv.DictReader(f.open()):
            i=int(r['case']);m=r['mode'];d,b=refs[i]
            assert i in ids and m in modes and (i,m) not in rows
            l=int(r['length']);low=int(r['lower']);found=int(r['found']);elapsed=float(r['elapsed'])
            assert int(r['reference'])==d and 0<=low<=d and math.isfinite(elapsed) and 0<=elapsed<=budget+2 and float(r['budget'])==budget
            events=[(float(t),int(n)) for t,n in (x.split(':') for x in r['events'].split(';') if x)]
            assert all(0<=t<=elapsed+.02 and n>=d for t,n in events)
            assert all(a[0]<=b[0] and a[1]>b[1] for a,b in zip(events,events[1:]))
            if found:
                assert low<=d<=l and len(r['path'])==l and replay(b,r['path']) and events and events[-1][1]==l
            else:assert l==-1 and not events and not r['path']
            assert int(r['certified'])==int(bool(found and l==low))
            rows[i,m]=(r,events)
    assert set(rows)=={(i,m) for i in ids for m in modes}
    print('Cold benchmark: no supplied historical path, PDB loading excluded.')
    print('| mode | solved @ budget | exact @ budget | certified | extra @ budget (solved) | penalized mean exact time (s) | mean expanded | max RSS MiB |')
    print('|---|---:|---:|---:|---:|---:|---:|---:|')
    for m in modes:
        rr=[rows[i,m] for i in ids]
        found=sum(int(r['found']) for r,_ in rr)
        extra=sum(int(r['length'])-int(r['reference']) for r,_ in rr if int(r['found']))
        exact=sum(int(r['length'])==int(r['reference']) for r,_ in rr)
        et=[next((t for t,n in es if n==int(r['reference'])),float(budget)) for r,es in rr]
        print(f"| {m} | {found}/{len(ids)} | {exact}/{len(ids)} | {sum(int(r['certified']) for r,_ in rr)} | {extra} | {statistics.mean(et):.2f} | {statistics.mean(int(r['expanded']) for r,_ in rr):.0f} | {max(int(r['peak_rss_kib']) for r,_ in rr)/1024:.1f} |")
    print('\n| case | reference | '+' | '.join(modes)+' |')
    print('|---:|---:|'+'---:|'*len(modes))
    for i in ids:print(f"| {i} | {refs[i][0]} | "+" | ".join(f"{rows[i,m][0]['length']} ({rows[i,m][0]['elapsed']}s)" for m in modes)+" |")
    for t in [30,60,120,300]:
        if t>budget:continue
        print(f"\nAt {t}s: mode solved/exact/extra (solved only)")
        for m in modes:
            lens=[(min((n for sec,n in rows[i,m][1] if sec<=t),default=-1),refs[i][0]) for i in ids]
            print(m,sum(n>=0 for n,_ in lens),sum(n==d for n,d in lens),sum(n-d for n,d in lens if n>=0))
