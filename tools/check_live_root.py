#!/usr/bin/env python3
"""Independent 3x3 4+4 projection oracle; deterministic cache propagation check."""
from collections import deque
import random
N=9; Z=8; GOAL=tuple(range(N))
ADJ=[tuple(q for q in range(N) if abs(p//3-q//3)+abs(p%3-q%3)==1) for p in range(N)]
GROUPS=(tuple(range(4)),tuple(range(4,8)))
def component(pos,z):
    occupied=set(pos); seen={z}; q=[z]
    for p in q:
        for n in ADJ[p]:
            if n not in occupied and n not in seen:seen.add(n);q.append(n)
    return sum(1<<p for p in seen)
def key(b,group):
    pos=tuple(b.index(t) for t in group)
    return pos,component(pos,b.index(Z))
def oracle(group):
    root=key(GOAL,group); d={root:0}; q=deque([root])
    while q:
        s=q.popleft(); pos,free=s
        for i,p in enumerate(pos):
            for t in ADJ[p]:
                if not free>>t&1:continue
                nxt=list(pos);nxt[i]=t;nxt=tuple(nxt)
                k=(nxt,component(nxt,p))
                if k not in d:d[k]=d[s]+1;q.append(k)
    return d
def move(b,q):
    b=list(b);z=b.index(Z);b[z],b[q]=b[q],b[z];return tuple(b)
def main():
    rng=random.Random(20261207); ds=[oracle(g) for g in GROUPS]
    start=GOAL
    for _ in range(100):start=move(start,rng.choice(ADJ[start.index(Z)]))
    roots=[d[key(start,g)] for d,g in zip(ds,GROUPS)]
    cache=[{key(start,g):v} for g,v in zip(GROUPS,roots)]
    hits=improved=checks=0;total_plain=total_live=0
    for _ in range(2000):
        b=start;plain=roots[:];live=roots[:]
        for _ in range(40):
            q=rng.choice(ADJ[b.index(Z)]);side=b[q]//4
            for i,g in enumerate(GROUPS):live[i]=max(live[i],cache[i].get(key(b,g),0))
            b=move(b,q);plain[side]=abs(plain[side]-1);live[side]=abs(live[side]-1)
            k=key(b,GROUPS[side]);old=cache[side].get(k,0)
            if old>live[side]:hits+=1;live[side]=old
            cache[side][k]=max(old,live[side])
            for i,g in enumerate(GROUPS):
                exact=ds[i][key(b,g)]
                assert 0<=plain[i]<=live[i]<=exact and (exact-live[i])%2==0
                checks+=1
            improved+=sum(live)>sum(plain);total_plain+=sum(plain);total_live+=sum(live)
    print(f'oracle_states={list(map(len,ds))} root_distances={roots} checks={checks} cache_hits={hits} improved_steps={improved}/80000 mean_plain={total_plain/80000:.4f} mean_live={total_live/80000:.4f} cached={list(map(len,cache))}')
if __name__=='__main__':main()
