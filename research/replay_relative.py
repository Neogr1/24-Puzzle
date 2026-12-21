"""Replay an archived matrix against its input, checking coverage and duplicate trials."""
from check_matrix import inputs
from path_audit import walk
from pathlib import Path
import csv
root=Path('benchmarks/relative_beam')
spec={
 'initial':('miss',2048,[(0,0),(8,0),(16,0),(32,0),(181,0),(12,12)]),
 'confirm':('all',2048,[(0,0),(8,0)]),
 'wide':('extra',8192,[(0,0),(8,0),(16,0),(181,0)]),
 'xl':('miss',32768,[(0,0),(4,0),(8,0),(181,0)]),
 'direct':('direct',2048,[(0,0),(16,0),(12,12),(181,0)]),
 'guard':('guard',8192,[(0,0),(8,0),(181,0)]),
 'back':('extra',8192,[(-4,0),(-8,0)]),
 'hold':('hold',8192,[(181,0),(0,0),(8,0)])}
count=solutions=0
prior={}
for file,(source,width,modes) in spec.items():
    states=inputs(source+'.in')
    expected={(case,width,f,p) for case in states for f,p in modes}
    for k,w,f,p,u,n,t,path in csv.reader((root/(file+'.csv')).open()):
        key=(k,int(w),int(f),int(p))
        expected.remove(key)
        limit,board=states[k]
        assert int(u)==limit and int(n)>0 and float(t)>0
        if file=='initial':prior[key]=(n,path)
        if file=='confirm' and key in prior:assert prior[key]==(n,path)
        if path:
            walk(board,path)
            assert len(path)<limit
            if file!='direct':assert (limit-len(path))%2==0
            solutions+=1
        count+=1
    assert not expected,expected
print('validated',count,'rows,',solutions,'nonempty paths')
