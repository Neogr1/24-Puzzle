import numpy as np
from pathlib import Path
import base64,zlib
n=26**4
idx=np.arange(n,dtype=np.int32)
best=idx.copy()
for r in range(8):
    val=0
    for a in range(4):
        t=idx//26**a%26
        x,y,u,h=t%5-2,t//5-2,a%2,a//2
        if r&1:x,y,u,h=y,x,h,u
        if r&2:x,u=-x,1-u
        if r&4:y,h=-y,1-h
        val=val+np.where(t==25,25,12+x+5*y)*26**(u+2*h)
    best=np.minimum(best,val)
keys=idx[idx==best]
allw=[]
for j in range(3):
    txt=Path(f'res{j}.txt')
    encoded=Path(f'weights{j}.b64')
    w=np.zeros(n,dtype='<i2')
    if txt.exists():
        k,v,c=np.loadtxt(txt,dtype=int).T
        assert np.all(best[k]==k)
        w[k]=v
        encoded.write_bytes(base64.encodebytes(zlib.compress(w[keys].tobytes(),9)))
    if not encoded.exists():continue
    w[keys]=np.frombuffer(zlib.decompress(base64.decodebytes(encoded.read_bytes())),dtype='<i2')
    allw.append(w[best])
    allw[-1].tofile(f'p{j}.bin')
if len(allw)==3:np.rint(np.mean(allw,axis=0)).astype('<i2').tofile('p3.bin')
