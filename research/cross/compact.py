"""Three more randomized trials of 25 (paired with 23 on new inputs) and 262 new uniform boards."""
from inputs import ROOT,all_inputs,generate
from score import replay
from confirm import rows as previous_rows
import random,sys,csv,statistics
from pathlib import Path
def pool():
    previous=list(all_inputs())
    reference=[x for x in previous if x[0]<=1050]
    assert len(reference)==546
    for rep in [1,2,3]:
        x=list(reference)
        random.Random(202612230910+rep).shuffle(x)
        for i,k,*b in x:yield rep*10000+i,k,*b
    seen={tuple(b)for _,_,*b in previous+list(generate())}
    seen.update(tuple(map(int,line.split()[2:]))for line in (ROOT/'research/rank/training.txt').read_text().splitlines())
    seen.update(tuple(b) for _,_,*b in previous_rows())
    for i,k,*b in generate(262,202612230920):
        assert tuple(b) not in seen
        seen.add(tuple(b))
        yield 40000+i-3000,k,*b
def rows():
    data=list(pool())
    assert len(data)==1900
    yield from data[:546]
    yield from data[1638:1769]
    yield from data[546:1092]
    yield from data[1769:]
    yield from data[1092:1638]
def check(path):
    arm=[23,25]
    inputs={i:(k,b) for i,k,*b in rows()}
    assert len(inputs)==1900
    d={}
    for f in sorted(path.glob('trial_*.csv')):
        for r in csv.DictReader(open(f)):
            i,m=int(r['case']),int(r['mode'])
            if i<40000:assert m==25
            k,b=inputs[i];assert k==int(r['opt']) and m in arm and (i,m) not in d
            replay(b,r['path'])
            l=int(r['length'])
            assert int(r['lower'])<=len(r['path'])==l==int(r['rev'])<=int(r['relative'])<=int(r['beam'])
            if k>=0:assert int(r['lower'])<=k<=l and (l-k)%2==0
            assert 0<float(r['seconds'])<10
            d[i,m]=r
    assert len(d)==len(inputs)+262
    with open(path/'verified.csv','w') as f:
        w=csv.DictWriter(f,list(next(iter(d.values()))),lineterminator='\n')
        w.writeheader();w.writerows(d[key] for key in sorted(d))
    for lo,hi in [(10001,10496),(20001,20496),(11001,11050),(21001,21050),(30001,30496),(31001,31050),(40001,40262)]:
        print(lo,hi)
        for m in (arm if lo>40000 else [25]):
            a=[d[i,m] for i in range(lo,hi+1)]
            delta=[int(d[i,23 if lo>40000 else 25]['length'])-int(d[i,m]['length']) for i in range(lo,hi+1)]
            errors=[int(r['length'])-int(r['opt']) for r in a if int(r['opt'])>=0]
            t=[float(r['seconds']) for r in a]
            print(m,'match',errors.count(0) if errors else '-','extra',sum(errors) if errors else '-','worst',max(errors,default='-'),'mean/max s',round(statistics.mean(t),5),max(t),'late',sum(x>5 for x in t),'W/T/L vs 23' if lo>40000 else 'self',sum(x>0 for x in delta),delta.count(0),sum(x<0 for x in delta),'saved',sum(delta))
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--boundary':
        import bisect,itertools
        costs=list(itertools.accumulate((1+int(i>40000) for i,*_ in rows()),initial=0))
        assert costs[-1]==2162
        print(bisect.bisect_left(costs,int(sys.argv[2])*2162/19))
    elif len(sys.argv)>1:check(Path(sys.argv[1]))
    else:
        for r in rows():print(*r)
