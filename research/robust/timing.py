"""Validate paired fixed-work trials and summarize per-board ratios."""
from test32 import ROOT,statistics,csv,sys
from trace import rows
from score import replay

def main():
    if not __debug__:raise RuntimeError("assertions required")
    inputs={i:(b[:25],b[-1])for i,u,*b in rows() if b[-5] not in (8,15)}
    target=ROOT/'benchmarks/relative_robust/timing.csv'
    d={}
    for f in sys.argv[1:] or [target]:
        for r in csv.DictReader(open(f)):
            key=i,v,m=tuple(int(r[k])for k in ('case','repeat','local'))
            b,seq=inputs[i]
            assert key not in d and seq==r['path'] and float(r['seconds'])>0
            replay(b,seq)
            d[key]=r
    assert set(d)=={(i,v,m)for i in inputs for v in range(6) for m in range(2)}
    ratios=[]
    for i in inputs:
        assert len({int(d[i,v,m]['expanded'])for v in range(6)for m in range(2)})==1
        t=[float(d[i,v,1]['seconds'])/float(d[i,v,0]['seconds']) for v in range(6)]
        print(i,'expanded',d[i,0,0]['expanded'],'median elapsed ratio',round(statistics.median(t),4))
        ratios+=t
    print('faster',sum(x<1 for x in ratios),'of',len(ratios),'median ratio',round(statistics.median(ratios),5))
    if sys.argv[1:]:
        with open(target,'w')as f:
            w=csv.DictWriter(f,list(next(iter(d.values()))),lineterminator='\n')
            w.writeheader();w.writerows(d[k]for k in sorted(d))
if __name__=='__main__':main()
