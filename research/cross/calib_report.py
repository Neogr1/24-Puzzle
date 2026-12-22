"""Replay time-unlimited diagnostic trials. The first 116 informed arms 21 to 23. Arm 24 used all 176."""
from selection import selected
from inputs import ROOT,all_inputs
from analyze import dump,replay
import numpy as np
from scipy.optimize import milp,LinearConstraint,Bounds
from pathlib import Path
import csv,sys,collections
base=ROOT/'benchmarks/relative_cross'
parts=[('coarse',57),('second',7),('soft',24),('wide',10),('mid',18),('shift',60)]
inputs=list(selected())
assert len(inputs)==35
opt={i:k for i,k,*b in all_inputs()}
def import_raw(paths):
    data={}
    for f in paths:
        j=int(Path(f).stem.split('_')[-1])
        for n,r in enumerate(csv.DictReader(open(f))):
            k=j+n*len(paths)
            assert k not in data
            data[k]=r
    assert sorted(data)==list(range(176*35))
    offset=0
    for name,count in parts:
        dump([data[k] for k in range(offset,offset+count*35)],base/(name+'.csv'))
        offset+=count*35
def check(name,count):
    hits=collections.defaultdict(set)
    data=list(csv.DictReader(open(base/(name+'.csv'))))
    assert len(data)==count*35
    for j in range(count):
        keys=set()
        for idx,(i,u,*b) in enumerate(inputs):
            r=data[j*35+idx]
            assert int(r['case'])==i and int(r['upper'])==u
            key=tuple(int(r[t]) for t in ('variant','first','period','width'))
            keys.add(key)
            if r['path']:
                replay(b,r['path'])
                assert opt[i]<=len(r['path'])<u
                if len(r['path'])==opt[i]:hits[key].add(i)
        assert len(keys)==1
    print(name,len(data),'cases matching optimum in at least one trial',len(set().union(*hits.values())))
    return hits
def cover(hits):
    ix=sorted(i for i,u,*b in inputs)
    keys=sorted(hits)
    n=len(ix);m=len(keys)
    full=np.array([[i in hits[k]for k in keys]for i in ix],dtype=float)
    c=np.array([k[3]/2048*(1.25 if k[0]>=6 else .85 if k[0]>=3 else 1)for k in keys]+[0]*n)
    print('uncovered',[i for i,v in zip(ix,full)if not v.any()])
    for target in range(29,36):
        A=np.vstack([np.hstack([full,-np.eye(n)]),[0]*m+[1]*n])
        r=milp(c,integrality=np.ones(n+m),bounds=Bounds(0,1),constraints=LinearConstraint(A,[0]*n+[target],np.inf))
        if not r.success:break
        take=[k for k,flag in zip(keys,r.x[:m])if flag>.5]
        print(target,round(r.fun,3),take,'miss',sorted(set(ix)-set.union(*(hits[k]for k in take))))
if __name__=='__main__':
    if len(sys.argv)>1:import_raw(sys.argv[1:])
    hits={}
    for name,count in parts:
        if name=='shift':cover(hits)
        new=check(name,count)
        for k,v in new.items():
            if k in hits:assert v==hits[k]
            hits[k]=v
    cover(hits)
