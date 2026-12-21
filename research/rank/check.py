import numpy as np
import sys
from fit import encode,tile,patterns,npatterns,n
data=np.fromfile(sys.argv[1],np.uint8).reshape(-1,28)
scores=np.fromfile(sys.argv[2],np.int32).reshape(-1,2)
assert len(data)==2*len(scores)
v=np.fromstring(open(sys.argv[3]).read(),dtype=int,sep=' ')
w=np.zeros(n,dtype=np.int32)
w[:2]=v[:2]
w[2+npatterns+tile]=v[2:627]
w[2+patterns]=v[627:]
for x,y in zip(np.array_split(data,36),np.array_split(scores,36)):
    assert (encode(x)@w==y[:,1]-y[:,0]).all()
print(len(scores),'pairs match Python and C++')
