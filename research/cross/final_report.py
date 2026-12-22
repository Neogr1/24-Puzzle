"""Replay the frozen 23/24 comparison. Check all criteria separately per run."""
from confirm import rows
from inputs import ROOT
from analyze import load,dump
from report_data import compare
from pathlib import Path
import sys,collections,statistics
arms=[23,24]
cases={i:(k,b) for i,k,*b in rows()}
assert len(cases)==1900
alloc=collections.defaultdict(set)
for j,i in enumerate(cases):
    if i<40000:alloc[i%10000].add(j//100)
assert len(alloc)==546 and all(len(s)==3 for s in alloc.values())
d=ROOT/'benchmarks/relative_cross'
paths=[d/f'confirm_{r}.csv' for r in range(1,5)]
raw=load([Path(sys.argv[1])/'verified.csv'] if len(sys.argv)>1 else paths,cases,arms)
for pair in raw.values():
    for r in pair.values():
        assert int(r['length'])==int(r['rev'])<=int(r['relative'])<=int(r['beam'])
if len(sys.argv)>1:
    for j,f in enumerate(paths,1):dump([p[m] for i,p in raw.items() if i//10000==j for m in arms],f)
for rep in (1,2,3):
    print('Trial',rep)
    for name,lo,hi in [('public',1,496),('Korf',1001,1050)]:
        compare(name,{i:raw[i+rep*10000]for i in range(lo,hi+1)},arms)
for m in arms:
    misses=[]
    for rep in (1,2,3):
        group={i:raw[rep*10000+i][m] for i in range(1,497)}
        errors={i:int(r['length'])-int(r['opt']) for i,r in group.items()}
        misses.append({i for i,e in errors.items() if e})
        t=[float(r['seconds'])for r in group.values()]
        passed=len(misses[-1])<=4 and sum(errors.values())<=8 and max(errors.values())<=2 and statistics.mean(t)<=5
        print(m,rep,'gate',passed,'extra',sum(errors.values()),'max',max(errors.values()),'late',sum(v>5 for v in t))
    print(m,'ever missed',sorted(set.union(*misses)),'always missed',sorted(set.intersection(*misses)))
fresh={i:p for i,p in raw.items() if i>40000}
assert len(fresh)==262
compare('fresh262',fresh,arms)
for m in arms:
    gaps=[int(p[m]['length'])-int(p[m]['lower']) for p in fresh.values()]
    print(m,'gap to lower mean/max',statistics.mean(gaps),max(gaps))
compare('all',raw,arms)
