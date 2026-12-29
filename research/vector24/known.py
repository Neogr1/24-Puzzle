"""One complete fresh execution on both public datasets with frozen parameters."""
import random
from pathlib import Path
def load_known():
    d={}
    for name,base,n in [('deepcubea496',0,496),('korf50',200000,50)]:
        for line in Path('benchmarks',name+'.txt').read_text().splitlines():
            if line.strip() and not line.startswith('#'):
                i,r,*b=map(int,line.split())
                assert sorted(b)==list(range(25)) and 1<=i<=n and i+base not in d
                d[i+base]=(tuple(b),r,name)
        assert sum(v[2]==name for v in d.values())==n
    return d
if __name__=='__main__':
    d=load_known()
    order=list(d)
    random.Random(77149013).shuffle(order)
    with open('known.in','w')as f:
        for k in order:print(k,-1,*d[k][0],file=f)
