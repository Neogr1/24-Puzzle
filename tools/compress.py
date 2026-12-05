#!/usr/bin/env python3
"""Lossless MD residual, minimum-width and bit-plane compression using gzip."""
import argparse, gzip, hashlib, struct
from pathlib import Path
import numpy as np
BATCH=1<<17
def md_values(tiles,n):
    result=np.empty(n,dtype=np.uint8)
    for start in range(0,n,BATCH):
        count=min(BATCH,n-start); ranks=np.arange(start,start+count,dtype=np.uint32); digits=[]
        for i in range(len(tiles)-1,-1,-1):
            digits.append((ranks%(25-i)).astype(np.uint8));ranks//=25-i
        mask=np.zeros(count,dtype=np.uint32);d=np.zeros(count,dtype=np.uint8)
        for tile,digit in zip(tiles,reversed(digits)):
            remaining=digit.astype(np.int16);pos=np.zeros(count,dtype=np.uint8);found=np.zeros(count,dtype=bool)
            for p in range(25):
                free=((mask>>p)&1)==0;hit=free&~found&(remaining==0);pos[hit]=p;found|=hit;remaining-=free&~found
            mask|=np.left_shift(np.uint32(1),pos.astype(np.uint32));d+=np.abs(pos.astype(np.int16)//5-tile//5).astype(np.uint8)+np.abs(pos.astype(np.int16)%5-tile%5).astype(np.uint8)
        result[start:start+count]=d
    return result
def encode(v,layout,width):
    if layout==0:return v.tobytes()
    if layout==2:return b''.join(np.packbits((v>>i)&1,bitorder='little').tobytes() for i in range(width))
    return b''.join(np.packbits(((v[i:i+BATCH,None]>>np.arange(width,dtype=np.uint8))&1).reshape(-1),bitorder='little').tobytes() for i in range(0,len(v),BATCH))
def decode(raw,n,layout,w):
    if layout==0:return np.frombuffer(raw,dtype=np.uint8)
    if layout==2:
        stride=(n+7)//8;v=np.zeros(n,dtype=np.uint8)
        for b in range(w):v|=np.unpackbits(np.frombuffer(raw,dtype=np.uint8,count=stride,offset=b*stride),count=n,bitorder='little')<<b
        return v
    out=np.empty(n,dtype=np.uint8)
    for i in range(0,n,BATCH):
        size=min(BATCH,n-i);bits=np.unpackbits(np.frombuffer(raw,dtype=np.uint8,count=(size*w+7)//8,offset=i*w//8),count=size*w,bitorder='little').reshape(size,w)
        out[i:i+size]=np.sum(bits<<np.arange(w,dtype=np.uint8),axis=1)
    return out
def compress(path):
    raw=path.read_bytes();v=np.frombuffer(raw,dtype=np.uint8);tiles=list(map(int,path.stem.split('_')));md=md_values(tiles,len(v));diff=v.astype(np.int16)-md
    if np.any(diff<0) or np.any(diff&1):raise ValueError('invalid MD residual: '+str(path))
    residual=(diff//2).astype(np.uint8);initial=gzip.compress(raw,9,mtime=0);best=(len(initial),0,0,8,initial)
    for transform,values in [(0,v),(1,residual)]:
        width=max(1,int(values.max()).bit_length())
        for layout in (0,1,2):
            w=8 if layout==0 else width
            header=b'P24D'+bytes((transform,layout,w,0))+struct.pack('<I',len(v))
            payload=gzip.compress(header+encode(values,layout,w),9,mtime=0)
            if len(payload)<best[0]:best=(len(payload),transform,layout,w,payload)
    size,t,l,w,payload=best;decoded=gzip.decompress(payload)
    if decoded[:4]==b'P24D':
        recovered=decode(decoded[12:],len(v),l,w)
        if t:recovered=md.astype(np.uint16)+2*recovered.astype(np.uint16)
    else:recovered=np.frombuffer(decoded,dtype=np.uint8)
    if not np.array_equal(v,recovered):raise RuntimeError('round-trip mismatch')
    target=Path(str(path)+'.gz');target.write_bytes(payload)
    print(f'{path}: {len(v):,} -> {size:,} bytes, max residual={int(residual.max())}, transform={t}, layout={l}, width={w}, sha256={hashlib.sha256(raw).hexdigest()}',flush=True)
def main():
    p=argparse.ArgumentParser();p.add_argument('files',nargs='+',type=Path);a=p.parse_args()
    for path in a.files:compress(path)
if __name__=='__main__':main()
