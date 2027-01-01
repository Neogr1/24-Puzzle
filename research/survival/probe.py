import sys,csv,statistics
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'research/robust'))
from screen import sample
from test32 import random_boards,replay
old=ROOT/'benchmarks/relative_robust'
dest=ROOT/'benchmarks/relative_survival'
def residual():
    with (old/'holdout_env.csv').open() as stream:
        rev=next(csv.DictReader(stream))['revision']
    for m,rows,files in [
        (32,sample(rev),sorted(old.glob('screen_*.csv'))),
        (33,random_boards(),[old/'early_4.csv']+list((ROOT/'benchmarks/relative_transfer').glob('pilot_*.csv')))]:
        d={}
        for f in files:
            if f.name=='pilot_env.csv':continue
            with f.open() as stream:
                for r in csv.DictReader(stream):
                    i=int(r['case'])%40000
                    d.setdefault(i,{})[int(r['mode'])]=r['path']
        for i,u,*b in rows:
            g=d[i];assert set(g)=={12,23,25,m}
            path=min(g.values(),key=lambda p:(len(p),p))
            if len(g[m])==len(path):continue
            assert len(g[m])==len(path)+2
            replay(b,path)
            yield i+(40000 if m==33 else 0),len(path)+2,*b,path
def audit(files):
    boards={i:(u,b[:-1])for i,u,*b in residual()}
    assert len(boards)==36
    d={}
    for f in files:
        for r in csv.DictReader(open(f)):
            i,j,k=key=tuple(int(r[x])for x in ('case','schedule','profile'))
            u,b=boards[i]
            assert key not in d and 0<=int(r['lost'])<u
            if r['path']:
                replay(b,r['path'])
                assert len(r['path'])<u
            d[key]=r
    assert set(d)=={(i,j,k)for i in boards for j in range(10) for k in range(4)}
    for k in range(4):
        a=[r for (i,j,p),r in d.items()if p==k]
        lost=[int(r['lost'])for r in a if int(r['lost'])]
        print(k,'hits',sum(bool(r['path'])for r in a),'boards',len({r['case']for r in a if r['path']}),'lost',len(lost),'median',statistics.median(lost),'by40',sum(x<=40 for x in lost),'expanded',sum(int(r['expanded'])for r in a))
    for j in range(10):
        print(j,[sum(bool(d[i,j,k]['path'])for i in boards)for k in range(4)])
    return d
if __name__=='__main__':
    if len(sys.argv)==1:
        rows=list(residual());assert len(rows)==36
        for i,u,*b in rows:print(i,u,*b[:-1],0,0,0,0,b[-1])
    elif sys.argv[1]=='--archive':audit([dest/'probes.csv'])
    else:
        folder=Path(sys.argv[1])
        d=audit(sorted(folder.glob('trial_*.csv')))
        with open(folder/'probes.csv','w')as f:
            w=csv.DictWriter(f,list(next(iter(d.values()))),lineterminator='\n')
            w.writeheader();w.writerows(d[k]for k in sorted(d))
