import sys
sys.path[:0]=['..','../v2','../v3','../v4']
import run,random
from bench import neighbors
from stats import audit
from pathlib import Path
import csv
def synthetic(w,n,seed):
    rng=random.Random(seed+w);rows=run_uniform(w,n//3,seed)
    for i in range(n//3,n):
        z=w*w-1;b=list(range(z+1));prev=-1
        for j in range(rng.randrange(70,900 if w==7 else 570)):
            q=rng.choice([p for p in neighbors(z,w)if p!=prev])
            b[q],b[z]=b[z],b[q];prev,z=z,q
        rows.append((i,-1,b))
    return rows
run_uniform=run.generate
if __name__=='__main__':
    run.generate=synthetic
    if sys.argv[1]=='run':run.run('train',384,392821,lambda w:[('/tmp/mix',[1],.58,'t')])
    for w in (6,7):
        boards,g=audit('train',w)
        assert len(boards)==len(g['t1'])==384
        with open(f'train{w}.txt','w')as out:
            for i,b in boards.items():
                p=g['t1'][i]['path']
                if p:print(*b,p,file=out)
