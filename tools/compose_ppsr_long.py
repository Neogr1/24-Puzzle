"""Second-round critical overlaps, D4 canonical strict rule storage."""
import json,sys
from pathlib import Path
from collections import defaultdict,Counter
from compose_ppsr_overlap import equal_rows,positions,perm
def rows(path):
    for l in Path(path).read_text().splitlines():
        z,a,b=l.split();yield int(z),a,'' if b=='-' else b
def xy(p,k):
    r,c=divmod(p,5)
    if k>=4:c=4-c
    for _ in range(k%4):r,c=c,4-r
    return r*5+c
def transform(z,a,k):
    v=positions(z,a)
    t=[xy(p,k) for p in v]
    s=''.join({-1:'L',1:'R',-5:'U',5:'D'}[q-p] for p,q in zip(t,t[1:]))
    return t[0],s
def canonical(z,a,b):
    return min((transform(z,a,k)[0],transform(z,a,k)[1],transform(z,b,k)[1]) for k in range(8))
def main(equal,prior,out):
    pre=defaultdict(list);suf=defaultdict(list)
    for z,e,f in equal_rows(equal):
        for a,b in ((e,f),(f,e)):
            v=positions(z,b)
            for k in range(4,len(b)):
                pre[z,b[:k]].append((z,a,b))
                suf[v[-k-1],b[-k:]].append((z,a,b))
    canon={};hist=Counter();attempt=0;limit=150000
    def add(z,a,b):
        nonlocal attempt
        attempt+=1
        if not 23<=len(a)<=30 or len(b)>=len(a):return
        if any(x+y in ('LR','RL','UD','DU') for x,y in zip(a,a[1:])):return
        key=canonical(z,a,b)
        if key in canon:return
        assert perm(z,a)==perm(z,b)
        cz,ca,cb=key
        assert perm(cz,ca)==perm(cz,cb)
        canon[key]=None;hist[len(a)]+=1
    # Second round: longest first, capped by number of symmetry orbits.
    for z,a,b in sorted(rows(prior),key=lambda x:(-len(x[1]),x)):
        v=positions(z,a)
        for k in range(4,min(len(a),12)):
            for rz,e,f in suf.get((z,a[:k]),()):
                add(rz,e+a[k:],f[:-k]+b)
                if len(canon)>=limit:break
            if len(canon)>=limit:break
            for rz,e,f in pre.get((v[-k-1],a[-k:]),()):
                add(z,a[:-k]+e,b+f[k:])
                if len(canon)>=limit:break
            if len(canon)>=limit:break
        if len(canon)>=limit:break
    # Keep canonical artifact; expand each orbit to exact verified lookup rules.
    target=Path(out)
    with target.open('w') as f:
        for z,a,b in sorted(canon):f.write(f'{z} {a} {b or "-"}\n')
    expanded={}
    for z,a,b in canon:
        for k in range(8):
            rz,ra=transform(z,a,k);_,rb=transform(z,b,k)
            key=(rz,ra)
            if key not in expanded or (len(rb),rb)<(len(expanded[key]),expanded[key]):expanded[key]=rb
    with target.with_suffix('.expanded').open('w') as f:
        for (z,a),b in sorted(expanded.items()):f.write(f'{z} {a} {b or "-"}\n')
    print(json.dumps(dict(attempts=attempt,orbits=len(canon),expanded=len(expanded),by_length=hist,cap_hit=len(canon)>=limit),sort_keys=True))
if __name__=='__main__':main(*sys.argv[1:])
