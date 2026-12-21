"""Fixed sample with no optimal lengths. Internal tiles 0..23, hole 24."""
import random
def generate(n=56,seed=20261222):
    rng=random.Random(seed)
    seen=set()
    while len(seen)<n:
        b=list(range(25))
        rng.shuffle(b)
        inversions=sum(a>c and a!=24 for j,c in enumerate(b) for a in b[:j])
        if inversions%2:
            u,v=b.index(0),b.index(1)
            b[u],b[v]=b[v],b[u]
        if tuple(b) in seen:continue
        seen.add(tuple(b))
        yield 3000+len(seen),-1,*b
if __name__=='__main__':
    for row in generate():print(*row)
