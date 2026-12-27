from pathlib import Path
import numpy as np
D=np.dtype([('b','u1',49),('z','u1'),('expert','u1'),('model','u1'),('id','<u2'),('span','<u2'),('width','<u2'),('length','<i2',4),('nodes','<u2',4)])
a=np.concatenate([np.fromfile('/tmp/border19-'+str(i),dtype=D) for i in range(8)]).reshape(-1,2)
assert (a['id'][:,0]==a['id'][:,1]).all()
a=a[(a['id'][:,0]>=352)&(a['length'][:,:,0]>0).all(axis=1)]
assert len(a)==6401
b=a['b'].reshape(-1,49).astype(int)
z=a['z'].ravel().astype(int)
ix=np.arange(len(z))
def squares(b,z):
    f=np.arange(49)
    c=4+np.sign(b%7-f%7)+3*np.sign(b//7-f//7)
    c[ix,z]=9
    c=c.reshape(-1,7,7)
    return (c[:,:-1,:-1]+10*c[:,:-1,1:]+100*c[:,1:,:-1]+1000*c[:,1:,1:]).reshape(-1,36)
keys=np.column_stack([squares(b,z),squares(b.argsort(axis=1),b[ix,z])])
raw=Path('edge.cpp').read_text()
raw=raw.replace('assert(a.m[0].base<=a.m[1].base);','''assert(a.m[0].base<=a.m[1].base);
            if(held)cerr<<a.m[1].base-a.m[0].base<<"\\n";''')
Path('measure.cpp').write_text(raw)
import subprocess
subprocess.run(['g++','-O3','-march=native','-std=c++20','measure.cpp','-o','/tmp/measure19'],check=True)
import io
# Training is deterministic. Regenerate the same table and check identity.
original=Path('w8.txt').read_bytes()
p=subprocess.run(['/tmp/measure19','8'],check=True,capture_output=True)
assert Path('w8.txt').read_bytes()==original
gap=np.loadtxt(io.BytesIO(p.stderr))
delta=a['length'][:,0,0]-a['length'][:,1,0]
def metric(name,use):
    diff=delta*use
    n=np.bincount(a['id'][:,0]-352,minlength=32)
    d=np.bincount(a['id'][:,0]-352,weights=diff,minlength=32)
    draws=np.random.default_rng(3828).integers(0,32,(10000,32))
    ci=np.quantile(d[draws].sum(1)/n[draws].sum(1),[.025,.975])
    print(name,'switch',use.sum(),'saved',diff.sum(),'wins',(diff>0).sum(),'losses',(diff<0).sum(),'per pair',round(diff.mean(),4),'cluster CI',ci.round(4),'positive boards',(d>0).sum())
for mode in [32,61,72,81,82,84,86]:
    w=np.loadtxt('w%d.txt'%(mode//10)).ravel()*(mode%10)/4
    w=np.sign(w)*np.floor(abs(w)+.5)
    scores=w[keys].sum(1).reshape(-1,2)
    use=gap+10*(scores[:,1]-scores[:,0])<0
    metric(mode,use)
