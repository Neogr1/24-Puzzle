"""Bounded critical-overlap synthesis, no corpus-dependent rule selection."""
import sys, json
from pathlib import Path
from collections import defaultdict, Counter
LABEL='LRUD'
def decode(c,n):return ''.join(LABEL[(c>>(2*i))&3] for i in range(n))
def positions(z,s):
    out=[z]
    for m in s:
        q=z+{'L':-1,'R':1,'U':-5,'D':5}[m]
        assert 0<=q<25 and (m not in 'LR' or z//5==q//5)
        out.append(q);z=q
    return out
def perm(z,s):
    p=list(range(25));v=positions(z,s)
    for a,b in zip(v,v[1:]):p[a],p[b]=p[b],p[a]
    return tuple(p)
def strict_rows(file):
    for line in Path(file).read_text().splitlines():
        z,n,c,k,d=map(int,line.split())
        yield z,decode(c,n),decode(d,k)
def equal_rows(file):
    for line in Path(file).read_text().splitlines():
        z,a,b=line.split();yield int(z),a,b
def main(strict,equal,out):
    eq=list(equal_rows(equal));pre=defaultdict(list);suf=defaultdict(list)
    for z,e,f in eq:
        assert len(e)==len(f) and f<e and perm(z,e)==perm(z,f)
        # Both orientations: equal substitution is only an offline witness.
        for a,b in ((e,f),(f,e)):
            v=positions(z,b)
            for k in range(4,len(b)):
                pre[z,b[:k]].append((z,a,b))
                suf[v[-k-1],b[-k:]].append((z,a,b))
    rules={};hist=Counter();attempt=0;limit=300000
    def add(z,a,b):
        nonlocal attempt
        attempt+=1
        if not 15<=len(a)<=30 or len(b)>=len(a):return
        if any(x+y in ('LR','RL','UD','DU') for x,y in zip(a,a[1:])):return
        key=(z,a);old=rules.get(key)
        if old is not None and (len(old),old)<=(len(b),b):return
        assert perm(z,a)==perm(z,b) and (len(a)-len(b))%2==0
        rules[key]=b
    # Deterministically visit longer strict inputs first. Cap retained rules.
    for z,a,b in sorted(strict_rows(strict),key=lambda x:(-len(x[1]),x)):
        v=positions(z,a)
        for k in range(4,len(a)):
            for rz,e,f in suf.get((z,a[:k]),()):
                add(rz,e+a[k:],f[:-k]+b)
                if len(rules)>=limit:break
            if len(rules)>=limit:break
            for rz,e,f in pre.get((v[-k-1],a[-k:]),()):
                add(z,a[:-k]+e,b+f[k:])
                if len(rules)>=limit:break
            if len(rules)>=limit:break
        if len(rules)>=limit:break
    with Path(out).open('w') as f:
        for (z,a),b in sorted(rules.items()):
            hist[len(a)]+=1;f.write(f'{z} {a} {b or "-"}\n')
    print(json.dumps(dict(equal=len(eq),attempts=attempt,strict_overlap=len(rules),by_length=hist,cap_hit=len(rules)>=limit),sort_keys=True))
if __name__=='__main__':main(*sys.argv[1:])
