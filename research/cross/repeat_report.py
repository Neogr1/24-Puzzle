"""Verify saved replications and measure stability. Never merge or select returned paths."""
from repeat import rows,ROOT
from inputs import all_inputs
from analyze import load,dump
from report_data import compare
from pathlib import Path
import sys,collections
d=ROOT/'benchmarks/relative_cross'
arms=[19,22,23]
cases={i:(k,b) for i,k,*b in rows()}
assert len(cases)==1292
shards=collections.defaultdict(set)
for j,i in enumerate(cases):
    if i<30000:shards[i%10000].add(j//68)
assert len(shards)==546 and all(len(v)==2 for v in shards.values())
files=[d/f'repeat_{m}.csv' for m in arms]
raw=load([Path(sys.argv[1])/'verified.csv'] if len(sys.argv)>1 else files,cases,arms)
if len(sys.argv)>1:
    for m,f in zip(arms,files):dump([p[m] for p in raw.values()],f)
original=load([d/f'run_{m}.csv' for m in arms],{i:(k,b)for i,k,*b in all_inputs()},arms)
runs=[original]+[{i-offset:p for i,p in raw.items() if offset<i<=offset+1050} for offset in [10000,20000]]
for j,r in enumerate(runs):
    print('Run',j+1)
    for name,lo,hi in [('public',1,496),('Korf',1001,1050)]:
        compare(name,{i:r[i]for i in range(lo,hi+1)},arms)
for m in arms:
    def hits(group):return {i for i in range(1,497) if group[i][m]['length']==group[i][m]['opt']}
    groups=list(map(hits,runs))
    missed=set(range(1,497))-set.intersection(*groups)
    print('arm',m,'always matched',496-len(missed),'ever missed',sorted(missed),'always missed',sorted(set(range(1,497))-set.union(*groups)))
    print('every public gate by repeat',[(len(hits(group))>=492 and sum(int(group[i][m]['length'])-int(group[i][m]['opt']) for i in range(1,497))<=8 and max(int(group[i][m]['length'])-int(group[i][m]['opt']) for i in range(1,497))<=2 and sum(float(group[i][m]['seconds'])for i in range(1,497))<=5*496)for group in runs])
fresh={i:p for i,p in raw.items() if i>30000}
compare('new200',fresh,arms)
compare('fresh360',{**fresh,**{i:p for i,p in original.items()if i>6000}},arms)
compare('random614',{**fresh,**{i:p for i,p in original.items()if i>4000}},arms)
compare('all repeats',raw,arms)
