"""Exact paired sign test, excluding ties. Descriptive only on this fixed mixture."""
from math import comb
from measure import read
def distribution():
    d=[]
    for tag in ['control','model','web']:
        d.append({int(r['id']):len(r['path'])for t in 'AB' for r in read(tag+t) if int(r['id'])>=600000})
    for i,j in [(0,1),(2,1)]:
        assert len(d[j])==128 and d[i].keys()==d[j].keys()
        for group in ['all','uniform','walk80','walk300','md96']:
            z=[v-d[j][k]for k,v in d[i].items() if group=='all' or k//1000==600+['all','uniform','walk80','walk300','md96'].index(group)]
            w,l=sum(t>0 for t in z),sum(t<0 for t in z)
            p=min(1.,2*sum(comb(w+l,m)for m in range(min(w,l)+1))/2**(w+l))
            print('paired sign',('control' if not i else 'early'),group,w,len(z)-w-l,l,'p %.6f'%p)
