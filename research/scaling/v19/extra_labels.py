import numpy as np
from pathlib import Path
import hashlib
D=np.dtype([('b','u1',49),('z','u1'),('expert','u1'),('model','u1'),('id','<u2'),('span','<u2'),('width','<u2'),('length','<i2',4),('nodes','<u2',4)])
data=[]
for i in range(8):
    p=Path(f'/tmp/extra19-{i}')
    print(i,hashlib.sha256(p.read_bytes()).hexdigest())
    data.append(np.fromfile(p,dtype=D))
a=np.concatenate(data)
assert len(a)==384*256 and (np.bincount(a['id'])==256).all() and a['nodes'].max()<=4096
for name,g in [('train',a[a['id']<352]),('validation',a[a['id']>=352])]:
    v=g['length']
    print(name,len(g),'legal',(v>=0).sum(),'solved',(v>0).sum(),'unfinished',(v==0).sum(),'expanded',g['nodes'].sum())
