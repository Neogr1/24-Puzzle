from data import *
import hashlib
db=archive()
hard=[(k,*v[:2])for k,v in sorted(db.items()) if v[2]]
public=[]
for row in open('benchmarks/deepcubea496.txt'):
    if row.startswith('#') or not row.strip():continue
    k,d,*b=map(int,row.split())
    public.append((k,tuple(b),d))
public=sorted(public,key=lambda x:(-x[2],x[0]))[:12]
rng=random.Random(27813842)
used={b for b,p,_ in db.values()}|{b for i,b,d in public}
fresh=[]
while len(fresh)<32:
    b=list(range(25));rng.shuffle(b)
    if sum(x>y for j,x in enumerate(b) if x<24 for y in b[j+1:])%2 or tuple(b) in used:continue
    fresh.append((50001+len(fresh),tuple(b),-1));used.add(tuple(b))
rows=hard+public+fresh
assert len({b for i,b,d in rows})==len(rows)==80
rng.shuffle(rows)
if __name__=='__main__':
    for key,group in [('left',rows[:40]),('right',rows[40:])]:
        with open(key+'.in','w')as f:
            for i,b,d in group:print(i,-1,*b,file=f)
        print(key,hashlib.sha256(Path(key+'.in').read_bytes()).hexdigest())
    print('public',[(k,d)for k,b,d in public])
def unseen():
    # Uniform permutations in the archived pilot. Exclude previous failures.
    keys=[k for k,(b,p,d) in sorted(db.items()) if k>40000 and not d and ((k-40001+(k-40001)//4)%2==0)]
    assert len(keys)==227
    return {k:db[k]for k in random.Random(582013).sample(keys,64)}
if __name__=='__main__':write('other',unseen())
