"""Check discrimination on the same unseen 30 boards for both distributions."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'rank'))
from fit import np,patterns,tile,n,npatterns,encode
def read(p):
    v=np.fromstring(open(p).read(),dtype=int,sep=' ')
    w=np.zeros(n,dtype=np.int32)
    w[:2]=v[:2];w[2+npatterns+tile]=v[2:627];w[2+patterns]=v[627:]
    return w
a=read('research/rank/weights.txt')
b=read('research/diversity/delta.txt')
for f in sys.argv[1:]:
    d=np.fromfile(f,dtype=np.uint8).reshape(-1,28)
    assert len(d)==720000
    x=encode(d[648000:])
    print(f)
    for k,w in [('base',a),('base+0.5',2*a+b),('base+1',a+b),('hard',b)]:
        s=x@w
        print(k,round(np.mean((s>0)+.5*(s==0)),6))
