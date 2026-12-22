"""Recompute compact results from stored paths or a fresh GitHub Actions artifact."""
from compact import rows
from inputs import ROOT
from analyze import load,dump
from report_data import compare
from pathlib import Path
import csv,itertools,collections,statistics,sys
d=ROOT/'benchmarks/relative_cross'
cases={i:(k,b)for i,k,*b in rows()}
assert len(cases)==1900
costs=list(itertools.accumulate((1+int(i>40000) for i in cases),initial=0))
import bisect
cut=[bisect.bisect_left(costs,j*2162/19) for j in range(20)]
alloc=collections.defaultdict(set)
for j,i in enumerate(cases):
    assert (i>40000)==(546<=j<677 or 1223<=j<1354)
    if i<40000:alloc[i%10000].add(bisect.bisect_right(cut,j)-1)
assert len(alloc)==546 and all(len(v)==3 for v in alloc.values())
paths=[d/f'compact_{j}.csv'for j in range(1,5)]
if len(sys.argv)>1:
    from compact import check
    folder=Path(sys.argv[1])
    check(folder)
    data=list(csv.DictReader(open(folder/'verified.csv')))
    for j,p in enumerate(paths,1):
        dump([r for r in data if int(r['case'])//10000==j],p)
known=load(paths[:3],{i:c for i,c in cases.items()if i<40000},[25])
fresh=load(paths[3:],{i:c for i,c in cases.items()if i>40000},[23,25])
misses=[]
for rep in (1,2,3):
    print('Trial',rep)
    for name,lo,hi in [('public',1,496),('Korf',1001,1050)]:
        group={i:known[i+rep*10000]for i in range(lo,hi+1)}
        compare(name,group,[25])
        if name=='public':
            errors={i:int(p[25]['length'])-int(p[25]['opt']) for i,p in group.items()}
            misses.append({i for i,e in errors.items() if e})
            t=[float(p[25]['seconds'])for p in group.values()]
            passed=len(misses[-1])<=4 and sum(errors.values())<=8 and max(errors.values())<=2 and statistics.mean(t)<=5
            print('gate',passed,'extra',sum(errors.values()),'max',max(errors.values()),'late',sum(v>5 for v in t))
print('ever missed',sorted(set.union(*misses)),'always missed',sorted(set.intersection(*misses)))
compare('fresh262',fresh,[23,25])
for m in (23,25):
    gaps=[int(p[m]['length'])-int(p[m]['lower'])for p in fresh.values()]
    print(m,'gap to lower mean/max',statistics.mean(gaps),max(gaps))
