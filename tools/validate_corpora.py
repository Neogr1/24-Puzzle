#!/usr/bin/env python3
"""Validate corpus integrity and replay published reference paths; no pickle execution."""
import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "benchmarks"
def load(name):
    result={}
    for line in (ROOT/name).read_text().splitlines():
        if not line or line.startswith("#"): continue
        i,d,*b=map(int,line.split())
        if i in result or sorted(b)!=list(range(25)) or d<=0:
            raise ValueError(f"bad case {name}:{i}")
        md=sum(abs(p//5-t//5)+abs(p%5-t%5) for p,t in enumerate(b) if t!=24)
        inv=sum(a>c for j,a in enumerate(b) if a!=24 for c in b[j+1:] if c!=24)
        if inv%2 or d<md or (d-md)%2: raise ValueError("invalid parity or distance")
        result[i]=(d,tuple(b))
    if list(result)!=list(range(1,len(result)+1)):raise ValueError("noncontiguous ids")
    if len({b for _,b in result.values()})!=len(result):raise ValueError("duplicate boards")
    return result

def replay(board,path):
    b=list(board);z=b.index(24)
    for c in path:
        p=z+{"L":-1,"R":1,"U":-5,"D":5}[c]
        if not 0<=p<25 or (c in "LR" and p//5!=z//5):raise ValueError("illegal reference move")
        b[z],b[p]=b[p],b[z];z=p
    return b==list(range(25))

def main():
    full=load("deepcubea496.txt");hold=load("deepcubea100.txt");reserve=load("deepcubea396.txt");korf=load("korf50.txt")
    assert (len(full),len(hold),len(reserve),len(korf))==(496,100,396,50)
    assert not (set(hold.values())&set(reserve.values()))
    assert set(full.values())==set(hold.values())|set(reserve.values())
    assert not ({b for _,b in full.values()}&{b for _,b in korf.values()})
    seen=set()
    with (ROOT/"deepcubea_reference_paths.csv").open(newline="") as f:
        for r in csv.DictReader(f):
            i=int(r["source_case"]);n=int(r["split_case"]);d=int(r["reference_length"]);b=tuple(map(int,r["board"].split()))
            assert i not in seen and full[i]==(d,b)
            subset={"holdout":hold,"reserve":reserve}[r["split"]]
            assert subset[n]==(d,b) and len(r["reference_path"])==d and replay(b,r["reference_path"])
            seen.add(i)
    assert len(seen)==496
    def hash_board(b):
        h=2166136261
        for t in b:h=((h^t)*16777619)&0xffffffff
        return h
    ids=sorted(full,key=lambda i:(hash_board(full[i][1]),i))[:100]
    assert list(hold.values())==[full[i] for i in sorted(ids)]
    for name,a in [("Korf50",korf),("DeepCubeA496",full),("holdout100",hold),("reserve396",reserve)]:
        ds=[d for d,b in a.values()]
        print(f"{name}: n={len(a)} min={min(ds)} max={max(ds)} mean={sum(ds)/len(ds):.5f}")
    print("PASS: 496 reference paths; split and corpus integrity")
if __name__=="__main__":main()
