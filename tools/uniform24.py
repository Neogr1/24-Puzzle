"""Uniform solvable 5x5 states, canonical goal [0..24], blank=24."""
import random,sys
from pathlib import Path
def parity(b):
    a=[t for t in b if t!=24]
    return sum(t>u for j,t in enumerate(a) for u in a[j+1:])%2
def generate(corpus,n=4096,seed=20261219):
    seen={tuple(map(int,l.split()[2:])) for l in Path(corpus).read_text().splitlines() if l.strip() and not l.startswith('#')}
    rng=random.Random(seed)
    for i in range(1,n+1):
        while True:
            b=list(range(25))
            for j in range(24,0,-1):
                k=rng.randrange(j+1)
                b[k],b[j]=b[j],b[k]
            if parity(b):
                j,k=b.index(0),b.index(1)
                b[k],b[j]=b[j],b[k]
            if tuple(b) not in seen:break
        seen.add(tuple(b))
        assert not parity(b) and sorted(b)==list(range(25))
        yield i,tuple(b)
if __name__=='__main__':
    print('# id reference_unknown=-1 tiles[25], blank=24')
    for i,b in generate(sys.argv[1]):print(i,-1,*b)
