import argparse, collections, csv, itertools, random, statistics, time
from functools import lru_cache
N=25; GOAL=tuple(range(N)); Z=24
ADJ=tuple(tuple(q for q in (p-5,p+5,p-1,p+1) if 0<=q<N and abs(q//5-p//5)+abs(q%5-p%5)==1) for p in range(N))
MD=tuple(tuple(abs(p//5-t//5)+abs(p%5-t%5) for t in range(N)) for p in range(N))
@lru_cache(None)
def stage(locked,targets):
    free=set(range(N))-set(locked); goals=set(targets)
    d={(z,)+targets:0 for z in free-goals}; q=collections.deque(d)
    while q:
        s=q.popleft(); z=s[0]
        for p in ADJ[z]:
            if p not in free:continue
            c=(p,)+tuple(z if x==p else x for x in s[1:])
            if c not in d:d[c]=d[s]+1;q.append(c)
    return d
@lru_cache(None)
def tail():
    cells=(12,13,14,17,18,19,22,23,24); idx={p:i for i,p in enumerate(cells)}
    a=tuple(tuple(idx[q] for q in ADJ[p] if q in idx) for p in cells)
    g=tuple(range(9));d={g:0};q=collections.deque([g])
    while q:
        s=q.popleft();z=s.index(8)
        for p in a[z]:
            c=list(s);c[z],c[p]=c[p],c[z];c=tuple(c)
            if c not in d:d[c]=d[s]+1;q.append(c)
    assert len(d)==181440
    return cells,idx,d
@lru_cache(None)
def plan(order):
    r=c=0;locked=set();out=[]
    for axis in order:
        line=tuple(r*5+i for i in range(c,5)) if axis=='R' else tuple(i*5+c for i in range(r,5))
        for targets in [(p,) for p in line[:-2]]+[line[-2:]]:
            table=stage(tuple(sorted(locked)),targets);out.append((frozenset(locked),targets,table));locked.update(targets)
        if axis=='R':r+=1
        else:c+=1
    assert (r,c)==(2,2)
    return out
ORDERS=tuple(''.join(x) for x in sorted(set(itertools.permutations('RRCC'))))
def solve(board,order,greedy):
    b=list(board);pos=[0]*25
    for i,t in enumerate(b):pos[t]=i
    path=[]
    def move(p):
        z=pos[Z];t=b[p];b[z],b[p]=b[p],b[z];pos[t]=z;pos[Z]=p;path.append(p)
    for locked,targets,d in plan(order):
        s=(pos[Z],)+tuple(pos[t] for t in targets)
        while d[s]:
            z=s[0];choices=[]
            for p in ADJ[z]:
                if p in locked:continue
                v=(p,)+tuple(z if x==p else x for x in s[1:])
                if d.get(v)==d[s]-1:choices.append((MD[z][b[p]]-MD[p][b[p]] if greedy else 0,p,v))
            _,p,s=min(choices);move(p)
        assert all(b[t]==t for t in targets)
    cells,idx,d=tail();s=tuple(idx[b[p]] for p in cells)
    while d[s]:
        z=pos[Z];i=idx[z]
        for p in ADJ[z]:
            if p not in idx:continue
            v=list(s);j=idx[p];v[i],v[j]=v[j],v[i];v=tuple(v)
            if d.get(v)==d[s]-1:move(p);s=v;break
        else:raise AssertionError('no tail move')
    assert tuple(b)==GOAL
    return path

def replay(board,path):
    b=list(board);z=b.index(Z)
    for p in path:
        assert p in ADJ[z];b[z],b[p]=b[p],b[z];z=p
    assert tuple(b)==GOAL

def sample(rng):
    b=list(GOAL);rng.shuffle(b)
    if sum(x>y for i,x in enumerate(b) if x!=Z for y in b[i+1:] if y!=Z)%2:
        i,j=b.index(0),b.index(1);b[i],b[j]=b[j],b[i]
    return tuple(b)

def main():
    p=argparse.ArgumentParser();p.add_argument('--count',type=int,default=200);p.add_argument('--corpus');a=p.parse_args()
    t=time.perf_counter();tail()
    for order in ORDERS:plan(order)
    print('precompute_s',time.perf_counter()-t,'stage_tables',stage.cache_info().currsize, file=__import__('sys').stderr)
    rng=random.Random(241208);cohorts={'uniform':[(sample(rng),-1) for _ in range(a.count)]}
    if a.corpus:
        rows=[]
        for l in open(a.corpus):
            if l.strip() and not l.startswith('#'):
                v=list(map(int,l.split()));assert len(v)==27;rows.append((tuple(v[2:]),v[1]))
        cohorts['korf']=rows
    w=csv.writer(__import__('sys').stdout);w.writerow(['cohort','mode','n','mean_length','max_length','mean_extra','over205','mean_ms'])
    for name,rows in cohorts.items():
        vals=[[],[],[]];times=[0.,0.,0.]
        for b,d in rows:
            t=time.perf_counter();x=solve(b,'RRCC',False);times[0]+=time.perf_counter()-t;replay(b,x);vals[0].append(len(x))
            t=time.perf_counter();y=solve(b,'RRCC',True);times[1]+=time.perf_counter()-t;replay(b,y);vals[1].append(len(y))
            t=time.perf_counter();paths=[solve(b,o,g) for o in ORDERS for g in (False,True)];times[2]+=time.perf_counter()-t
            for path in paths:replay(b,path)
            z=min(paths,key=len);vals[2].append(len(z));assert len(z)<=min(len(x),len(y))
            if d>=0:assert len(z)>=d
        for mode,v,s in zip(('fixed','md_tie','portfolio12'),vals,times):
            w.writerow([name,mode,len(v),statistics.mean(v),max(v),statistics.mean(x-d for x,(_,d) in zip(v,rows)) if all(d>=0 for _,d in rows) else '',sum(x>205 for x in v),s*1000/len(v)])
if __name__=='__main__':main()
