"""New, disjoint uniform states and non-backtracking walks. No target labels supplied."""
from pathlib import Path
import random,sys,csv,statistics
from sample import ROOT,out
from compact import rows as last
from confirm import rows as prior
from repeat import rows as older
from inputs import all_inputs,generate
from score import replay
def seen_boards():
    seen={tuple(map(int,s.split()[2:])) for s in (ROOT/'research/rank/training.txt').read_text().splitlines()}
    for f in [last,prior,older,all_inputs,generate]:
        seen.update(tuple(b)for _,_,*b in f())
    return seen
def walk(rng,steps):
    b=list(range(25));z=24;prev=-1
    for _ in range(steps):
        q=rng.choice([q for q in (z-1,z+1,z-5,z+5) if 0<=q<25 and abs(z%5-q%5)<=1 and q!=prev])
        b[q],b[z]=b[z],b[q]
        prev,z=z,q
    return b
def rows(seed=202612230038,n=480,exclude=None):
    assert n%4==0
    seen=seen_boards() if exclude is None else set(exclude)
    randoms=generate(n*2,seed)
    rng=random.Random(seed+1)
    for i in range(n):
        steps=[0,80,0,300][(i+i//4)%4]
        while True:
            b=walk(rng,steps) if steps else list(next(randoms)[2:])
            if tuple(b) not in seen and b!=list(range(25)):break
        seen.add(tuple(b))
        yield (i+1,-1,*b)
def kind(i):
    return ['uniform','walk80','uniform','walk300'][(i-1+(i-1)//4)%4]
def check(paths,inputs,arms,walk_ids=True):
    d={i:{} for i in inputs}
    for f in paths:
        for r in csv.DictReader(open(f)):
            i,m=int(r['case']),int(r['mode'])
            assert m in arms and m not in d[i] and int(r['opt'])==-1
            replay(inputs[i],r['path'])
            assert int(r['lower'])<=len(r['path'])==int(r['length'])
            assert 0<float(r['seconds'])<60
            d[i][m]=r
    for i,p in d.items():
        assert set(p)==set(arms)
        best=min(int(r['length'])for r in p.values())
        assert max(int(r['lower'])for r in p.values())<=best
        assert all((int(r['length'])-best)%2==0 for r in p.values())
        if walk_ids and kind(i)!='uniform':assert best<=int(kind(i)[4:])
    return d
def report(d):
    for k in ('uniform','walk80','walk300','all'):
        g=[p for i,p in d.items()if k=='all' or kind(i)==k]
        lo=[max(int(r['lower'])for r in p.values())for p in g]
        best=[min(int(r['length'])for r in p.values())for p in g]
        print(k,len(g),'certified',sum(a==b for a,b in zip(lo,best)),'best mean',round(statistics.mean(best),5))
        for m in sorted(g[0]):
            length=[int(p[m]['length'])for p in g]
            t=[float(p[m]['seconds'])for p in g]
            err=[x-y for x,y in zip(length,best)]
            print(m,'match',err.count(0),'mean/max excess',round(statistics.mean(err),5),max(err),'mean/max sec',round(statistics.mean(t),5),max(t),'late',sum(x>(30 if m==12 else 5) for x in t))
if __name__=='__main__':
    if len(sys.argv)==1:
        for row in rows():print(*row)
    else:
        path=Path(sys.argv[1]);d=check(sorted(path.glob('trial_*.csv')),{i:b for i,u,*b in rows()},[12,23,25])
        for m in (12,23,25):
            with open(path/f'pilot_{m}.csv','w')as f:
                w=csv.DictWriter(f,list(d[1][m]),lineterminator='\n')
                w.writeheader();w.writerows(p[m]for p in d.values())
        report(d)
