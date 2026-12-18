#!/usr/bin/env python3
"""Validate long seeded hard-case pilot; reference labels never influence search."""
import csv, json, math, statistics, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent
# This script is committed under tools/.
repo=ROOT.parent if (ROOT.parent/'benchmarks').exists() else ROOT
def replay(b, path):
    b=list(b); z=b.index(24)
    for m in path:
        dr,dc={"U":(-1,0),"D":(1,0),"L":(0,-1),"R":(0,1)}[m]
        r,c=divmod(z,5);r+=dr;c+=dc
        if not (0<=r<5 and 0<=c<5):return False
        p=5*r+c;b[z],b[p]=b[p],b[z];z=p
    return b==list(range(25))
def load_seeds():
    refs={}
    for l in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if not l or l.startswith('#'):continue
        i,d,*b=map(int,l.split());refs[i]=(d,b)
    seeds={}
    for l in (repo/'benchmarks/hard_seeded.txt').read_text().splitlines():
        x=l.split();i,d,*b=map(int,x[:-1]);path=x[-1]
        assert refs[i]==(d,b) and replay(b,path)
        seeds[i]=(d,b,path)
    return seeds
def main():
    root=Path(sys.argv[1]); budget=int(sys.argv[2]); ids=list(map(int,sys.argv[3].split(','))); modes=sys.argv[4].split(',')
    seeds=load_seeds(); rows={}
    for f in root.rglob('*.csv'):
        for r in csv.DictReader(f.open()):
            i=int(r['case']);m=r['mode'];d,b,seed=seeds[i]
            assert (i,m) not in rows and i in ids and m in modes
            l=int(r['length']); low=int(r['lower']);elapsed=float(r['elapsed'])
            assert int(r['reference'])==d and int(r['seed'])==len(seed) and d<=l<=len(seed) and 0<=low<=d
            assert int(r['certified'])==(l==low) and len(r['path'])==l and replay(b,r['path'])
            assert math.isfinite(elapsed) and 0<=elapsed<=budget+2 and float(r['budget'])==budget
            events=[(float(t),int(n)) for t,n in (x.split(':') for x in r['events'].split(';') if x)]
            assert events and events[0]==(0,len(seed)) and events[-1][1]==l
            assert all(0<=t<=elapsed+.02 and d<=n<=len(seed) for t,n in events)
            assert all(a[0]<=b[0] and a[1]>b[1] for a,b in zip(events,events[1:]))
            rows[i,m]=(r,events)
    assert set(rows)=={(i,m) for i in ids for m in modes},f"missing {set((i,m) for i in ids for m in modes)-set(rows)}"
    print('Selected diagnostic cohort; supplied historical incumbent; times are incremental, not cold solve times.')
    print('| mode | extra @ 30s | @ 60s | @ 120s | @ budget | exact @ budget | certified | mean expanded | max RSS MiB |')
    print('|---|---:|---:|---:|---:|---:|---:|---:|---:|')
    for m in modes:
        def lens(t):return [min(n for sec,n in rows[i,m][1] if sec<=t) for i in ids]
        def extra(t):return sum(n-seeds[i][0] for i,n in zip(ids,lens(t)))
        r=[rows[i,m][0] for i in ids]
        print(f"| {m} | {extra(30)} | {extra(60)} | {extra(min(120,budget))} | {extra(budget)} | {sum(n==seeds[i][0] for i,n in zip(ids,lens(budget)))}/{len(ids)} | {sum(int(x['certified']) for x in r)} | {statistics.mean(int(x['expanded']) for x in r):.0f} | {max(int(x.get('peak_rss_kib') or 0) for x in r)/1024:.1f} |")
    print('\n| case | reference | seed | '+' | '.join(modes)+' |')
    print('|---:|---:|---:|'+'---:|'*len(modes))
    for i in ids:print(f"| {i} | {seeds[i][0]} | {len(seeds[i][2])} | "+" | ".join(f"{rows[i,m][0]['length']} ({rows[i,m][0]['elapsed']}s)" for m in modes)+" |")
if __name__=='__main__':main()
