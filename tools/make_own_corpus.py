#!/usr/bin/env python3
"""Reproduce the fixed uniform stress corpus, independently of C++ std::shuffle."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]/"benchmarks"
MASK=(1<<32)-1
def make():
    state=0x24c0ffee
    def next32():
        nonlocal state
        state^=(state<<13)&MASK
        state^=state>>17
        state^=(state<<5)&MASK
        return state
    def rand(n):
        lim=(1<<32)//n*n
        while True:
            r=next32()
            if r<lim:return r%n
    seen=set()
    for file in ("korf50.txt","deepcubea496.txt"):
        for l in (ROOT/file).read_text().splitlines():
            if l and not l.startswith("#"):seen.add(tuple(map(int,l.split()[2:])))
    rows=[]
    while len(rows)<100:
        b=list(range(25))
        for i in range(24,0,-1):
            j=rand(i+1);b[i],b[j]=b[j],b[i]
        if sum(a>c for i,a in enumerate(b) if a!=24 for c in b[i+1:] if c!=24)%2:
            i,j=b.index(0),b.index(1);b[i],b[j]=b[j],b[i]
        if tuple(b) in seen:continue
        seen.add(tuple(b));rows.append(tuple(b))
    return rows
if __name__=="__main__":
    stored=[tuple(map(int,l.split()[2:])) for l in (ROOT/"own_uniform100.txt").read_text().splitlines() if l and not l.startswith("#")]
    assert stored==make()
    print("PASS: 100 deterministic, unique, uniform-solvable inputs")
