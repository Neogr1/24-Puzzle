"""Board generation and splits. No prior solution lengths go into timed runs."""
import csv, random, sys
from pathlib import Path
R=Path(__file__).resolve().parent
V=R.parent/'vector24'
sys.path[:0]=[str(R.parent/'recover24'),str(V)]
from data import play,archive
from known import load_known
def saved(tag):
    with (V/(tag+'.csv')).open() as f:return {int(r['id']):r for r in csv.DictReader(f)}
def develop():
    bank=archive()
    public=load_known()
    d={k:(b,len(p),'past') for k,(b,p,g) in bank.items() if g}
    d.update({k:public[k] for k in sorted((i for i in public if i<1000),key=lambda i:(-public[i][1],i))[:12]})
    p=saved('known')
    missed=[k for k,r in p.items() if len(r['path'])>public[k][1]]
    assert len(missed)==9
    for k in missed+[200010]:d[k]=public[k]
    a,b=[saved(t+'A')|saved(t+'B') for t in ['zref','ztrial']]
    prev=saved('ubaseE')|saved('ubaseF')
    x=saved('uguardE')|saved('uguardF')
    for k in [i for i in a if i>=101000 and len(a[i]['path'])!=len(b[i]['path'])]+[71019]:
        paths=[v[k]['path'] for v in (a,b,prev,x) if k in v]
        board=play(paths[0])
        assert all(play(s,board)==tuple(range(25)) for s in paths)
        d[k]=(board,min(map(len,paths)),'previous')
    assert len(d)==64 and len(set(b for b,_,_ in d.values()))==64
    old={k:(prev.get(k) or b.get(k) or p.get(k)) for k in d}
    for k,r in old.items():assert play(r['path'])==d[k][0]
    used={b for b,_,_ in list(bank.values())+list(public.values())+list(d.values())}|{play(r['path'])for r in list(b.values())+list(prev.values())}
    return d,old,used
def md(b):
    return sum(abs(i//5-t//5)+abs(i%5-t%5)for i,t in enumerate(b)if t!=24)
def sample(seed=1300187129):
    d,_,used=develop()
    rng=random.Random(seed)
    for kind,start,n,w in [('uniform',601000,48,0),('walk80',602000,16,80),('walk300',603000,16,300),('md96',604000,48,0)]:
        for k in range(start,start+n):
            while True:
                b=list(range(25))
                if not w:
                    rng.shuffle(b)
                    if sum(x>y for j,x in enumerate(b) if x<24 for y in b[j+1:])%2:continue
                else:
                    z=24;last=-1
                    for _ in range(w):
                        q=rng.choice([q for q in (z-1,z+1,z-5,z+5) if q!=last and 0<=q<25 and abs(q//5-z//5)+abs(q%5-z%5)==1])
                        b[z],b[q]=b[q],b[z];last,z=z,q
                if tuple(b) not in used and (kind!='md96' or md(b)>=96):break
            used.add(tuple(b));d[k]=(tuple(b),w or 181,kind)
    groups={'A':[],'B':[]}
    for group in ['dev','uniform','walk80','walk300','md96']:
        ids=sorted(k for k,v in d.items() if (k<600000 if group=='dev' else v[2]==group))
        rng.shuffle(ids)
        for j,t in enumerate(groups):groups[t]+=ids[j::2]
    for g in groups.values():rng.shuffle(g)
    assert len(d)==192 and len({b for b,_,_ in d.values()})==192
    return d,groups
def dump(tag,d,ids,threshold=False):
    with open(tag+'.in','w')as f:
        for k in ids:print(k,d[k][1]+2 if threshold else -1,*d[k][0],file=f)
def route(r):
    n=int(r['four'])
    return 2*((n>=102)+(n>=110))+(n==int(r['seed']))
if __name__=='__main__':
    d,old,_=develop()
    for j in range(6):
        ids=[k for k in d if route(old[k])==j]
        print(j,len(ids),[k for k in ids if int(old[k]['opening'])>d[k][1]])
    ids=sorted(d)
    random.Random(2219287).shuffle(ids)
    dump('grid',d,ids,True)
    dump('spot',d,ids[:16],True)
    dump('dev',d,ids)
    ds,g=sample()
    for t in g:dump('blind'+t,ds,g[t])
    print('prior',sum(len(old[k]['path'])<=d[k][1] for k in ids))
