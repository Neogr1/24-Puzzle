"""Early rejection only. A pass still requires both full 1000-board rounds."""
from test32 import ROOT,sys,Path,csv,kind
from holdout import generate_rounds
from pilot import check
def sample(rev):
    for j,rows in enumerate(generate_rounds(rev),1):
        cases=[(10000*j+i,-1,*b)for i,u,*b in rows if kind(i)=='uniform']
        assert len(cases)==500
        yield from cases[:160]
def audit(rev,paths):
    inputs={i:b for i,u,*b in sample(rev)}
    assert len(inputs)==320
    d=check(paths,inputs,[12,23,25,32],walk_ids=False)
    for j in [1,2]:
        group=[p for i,p in d.items()if i//10000==j]
        assert len(group)==160
        for m in (12,23,25,32):
            delta=[int(p[m]['length'])-min(int(r['length'])for r in p.values())for p in group]
            print('round',j,'model',m,'matches',delta.count(0),'extra',sum(delta),'max',max(delta),'late',sum(float(p[m]['seconds'])>(30 if m==12 else 5)for p in group),'max RSS MiB',round(max(int(p[m]['rss_kib'])for p in group)/1024,2))
        print('even if remaining 340 match, best possible',340+delta.count(0),'/500','mean excess at least',sum(delta)/500,'rejected',sum(delta)>10 or max(delta)>2)
    return d
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    rev=sys.argv[1]
    if len(sys.argv)==2:
        for r in sample(rev):print(*r)
    elif sys.argv[2]=='--archive':
        audit(rev,sorted((ROOT/'benchmarks/relative_robust').glob('screen_*.csv')))
    else:
        folder=Path(sys.argv[2])
        d=audit(rev,sorted(folder.glob('trial_*.csv')))
        for m in [12,23,25,32]:
            with open(folder/f'screen_{m}.csv','w')as f:
                w=csv.DictWriter(f,list(next(iter(d.values()))[m]),lineterminator='\n')
                w.writeheader();w.writerows(p[m]for p in d.values())
