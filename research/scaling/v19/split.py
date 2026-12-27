from bench import *
def generated(seed,n):
    rng=random.Random(seed)
    for _ in range(n):
        b=list(range(49))
        while True:
            rng.shuffle(b)
            if sum(t>u for j,t in enumerate(b)if t<48 for u in b[j+1:])%2==0:break
        yield tuple(b)
used={tuple(map(int,line.split()[:49])) for line in open("../v9/strong.txt")}
assert len(used)==384
for tag in ['dev','test','confirm','final','fresh']:
    b=source(tag)
    assert not set(map(tuple,b.values()))&used
    assert len(set(map(tuple,b.values())))==len(b)
    assert not {tuple(x)for k,x in b.items() if k>=1000}&set(map(tuple,states))
    print(tag,len(b),'overlap 0')
    used.update(map(tuple,b.values()))
