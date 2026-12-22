import sys
from train import read,encode,np
x=np.fromfile(sys.argv[1],np.uint8).reshape(-1,28)[648000:]
s=np.fromfile(sys.argv[2],np.int32).reshape(-1,2)[324000:]
assert len(x)==72000 and len(s)==36000
w=read('research/cross/second.txt')
v=encode(x)@w
assert (v==s[:,1]-s[:,0]).all()
print('held out C++ score difference OK',len(v),np.mean((v>0)+0.5*(v==0)))
