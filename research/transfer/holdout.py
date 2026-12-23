"""Post-freeze input generation and per-stratum acceptance for unseen boards."""
from pilot import rows,seen_boards,kind,check,Path
from score import replay
import math,statistics,random,csv,sys
# Exclude evaluated prefixes from later validation rounds while preserving
# the exact generator for replay of each archived prefix.
SCREENS=[('36efcf66162fd365ef572484221f13f8d3d777b100d076f6c259e05e6f3dec4e',160)]
def generate_rounds(revision):
    assert len(revision) in (40,64) and all(c in '0123456789abcdef'for c in revision)
    seen=seen_boards()
    seen.update(tuple(b) for _,_,*b in rows())
    seen.update(tuple(b) for i,u,*b in rows(202612230104,400,seen) if kind(i)=="uniform")
    seen.update(tuple(b) for i,u,*b in rows(202612230110,160,seen) if kind(i)=="uniform")
    seen.update(tuple(b) for i,u,*b in rows(202612231113,480,seen) if kind(i)=="uniform")
    seen.update(tuple(b) for i,u,*b in rows(202612231119,480,seen) if kind(i)=="uniform")
    seen.update(tuple(b) for i,u,*b in rows(202612231133,432,seen) if kind(i)=="uniform")
    for old,n in SCREENS:
        if revision==old:break
        for batch in draw(old,seen.copy()):
            boards=[tuple(b) for i,u,*b in batch if kind(i)=="uniform"]
            seen.update(boards[:n])
    yield from draw(revision,seen)
def draw(revision,seen):
    rng=random.Random(int(revision,16))
    for j in (1,2):
        data=list(rows(rng.getrandbits(64),1000,seen))
        assert len(data)==1000
        for i,u,*b in data:
            assert tuple(b) not in seen
            seen.add(tuple(b))
        yield data
def interval(h,n):
    z=1.959963984540054
    p=h/n
    mid=(p+z*z/(2*n))/(1+z*z/n)
    rad=z*math.sqrt((p*(1-p)+z*z/(4*n))/n)/(1+z*z/n)
    return (max(0,mid-rad),min(1,mid+rad))
def evaluate(d,m,budget=5):
    ok=True
    for k in ('uniform','walk80','walk300'):
        ix=[i for i in sorted(d) if kind(i)==k]
        assert ix
        errors=[];proved=[];gaps=[];t=[];rss=[]
        for i in ix:
            p=d[i]
            cap=int(k[4:])if k!='uniform'else math.inf
            shortest=min(cap,min(int(r['length'])for r in p.values()))
            lower=max(int(r['lower'])for r in p.values())
            assert 0<=lower<=shortest
            n=int(p[m]['length'])
            err=n-shortest
            assert err>=0 and err%2==0
            errors.append(err)
            if lower==shortest:proved.append(err)
            gaps.append(n-lower)
            t.append(float(p[m]['seconds']))
            rss.append(int(p[m]['rss_kib']))
        a=errors.count(0);b=len(ix)
        good=(a*100>=99*b and sum(errors)*50<=b and max(errors)<=2 and not any(proved)
              and max(t)<=budget and min(rss)>0 and max(rss)<=2*1024*1024)
        ok &= good
        print(k,m,'match',a,b,'Wilson95',*[round(x,5) for x in interval(a,b)],
              'extra sum/mean/max',sum(errors),round(statistics.mean(errors),6),max(errors),
              'certified match/total',proved.count(0),len(proved),
              'mean upper gap to shared LB',round(statistics.mean(gaps),4),
              'time mean/max',round(statistics.mean(t),5),max(t),'peak MiB',round(max(rss)/1024,2),
              'within thresholds',good)
    return ok
def judge(revision,mode,root):
    assert mode not in [12,23,25]
    ok=True
    for j,data in enumerate(generate_rounds(revision),1):
        folder=root/str(j)
        assert (folder/'revision.txt').read_text().strip()==revision
        inputs={i:b for i,u,*b in data}
        d=check(sorted(folder.glob('trial_*.csv')),inputs,[12,23,25,mode],walk_ids=False)
        print('Round',j)
        ok &= evaluate(d,mode)
    return ok
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Do not disable assertions')
    if len(sys.argv)==3:
        j=int(sys.argv[2]);assert j in (1,2)
        for row in list(generate_rounds(sys.argv[1]))[j-1]:print(*row)
    elif len(sys.argv)==4:
        sys.exit(0 if judge(sys.argv[1],int(sys.argv[2]),Path(sys.argv[3])) else 1)
    else:raise SystemExit('holdout.py REVISION ROUND or holdout.py REVISION MODE ROOT')
