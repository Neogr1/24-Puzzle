from pathlib import Path
import numpy as np
import base64,zlib,io
source=Path('transfer.dat')
packed=Path('transfer.b64')
if source.exists():
    packed.write_bytes(base64.encodebytes(zlib.compress(source.read_bytes(),9)))
a=np.loadtxt(io.BytesIO(zlib.decompress(base64.decodebytes(packed.read_bytes()))),dtype=int)
assert len(set(a[:,0]))==len(a) and a.shape==(16384,5)
x,y=a[:,1],a[:,2]
both=(x>0)&(y>0)
print('pairs',len(a),'both',both.sum(),'outside wins',((x>y)&both).sum(),'baseline solved',(x>0).sum())
for j,name in enumerate([72,86],3):
    use=a[:,j].astype(bool)
    new=np.where(use,y,x)
    ds=(x-new)[both]
    rng=np.random.default_rng(38174)
    samples=np.concatenate([rng.choice(ds,size=(100,len(ds))).mean(1) for _ in range(50)])
    print(name,'solved',(new>0).sum(),'recovered',((x==0)&(new>0)).sum(),'lost',((new==0)&(x>0)).sum(),'changes',use.sum(),'saved',ds.sum(),'wins',(ds>0).sum(),'losses',(ds<0).sum(),'per pair',ds.mean(),'CI',np.quantile(samples,[.025,.975]))
