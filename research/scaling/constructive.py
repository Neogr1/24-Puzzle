"""Deterministic row/column locking baseline (valid path, not optimal)."""
import csv,sys,time
from collections import deque
from pathlib import Path
from bench import replay,neighbors
def solve(board,w):
    b=list(board);n=w*w;z=b.index(n-1);locked=set();path=[]
    adj=[neighbors(p,w) for p in range(n)]
    def place(tiles):
        nonlocal z
        root=tuple(b.index(t) for t in tiles)+(z,)
        q=deque([root]);prev={root:None};end=None
        while q:
            s=q.popleft()
            if s[:-1]==tiles:end=s;break
            z0=s[-1]
            for z1 in adj[z0]:
                if z1 in locked:continue
                dest=tuple(z0 if p==z1 else p for p in s[:-1])+(z1,)
                if dest not in prev:prev[dest]=s;q.append(dest)
        if end is None:raise ValueError('unreachable abstract subgoal')
        route=[]
        while prev[end] is not None:route.append(end[-1]);end=prev[end]
        for z1 in reversed(route):
            path.append({-w:'U',w:'D',-1:'L',1:'R'}[z1-z])
            b[z],b[z1]=b[z1],b[z];z=z1
        locked.update(tiles)
        assert all(b[t]==t for t in locked)
    for r in range(w-2):
        for c in range(w-2):place((r*w+c,))
        place((r*w+w-2,r*w+w-1))
    for c in range(w-2):place(((w-2)*w+c,(w-1)*w+c))
    place(((w-2)*w+w-2,(w-2)*w+w-1,(w-1)*w+w-2))
    return ''.join(path)
if __name__=='__main__':
    folder=Path(sys.argv[1])
    for w in (4,6,7):
        with open(folder/f'constructive{w}.csv','w') as out:
            print('case,length,seconds,path',file=out)
            for r in csv.DictReader(open(folder/f'input{w}.csv')):
                b=list(map(int,r['board'].split()))
                start=time.perf_counter();s=solve(b,w);dt=time.perf_counter()-start
                replay(b,s,w)
                print(f"{r['case']},{len(s)},{dt:.6f},{s}",file=out,flush=True)
