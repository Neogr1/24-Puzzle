from collections import defaultdict,deque,Counter
from score_corner import check,boards,replay,repo
import csv,sys
from pathlib import Path
def combine(b,paths):
    g=defaultdict(dict);used=Counter()
    for path in paths:
        check(replay(b,path),path)
        a=b.copy();z=a.index(24)
        for m in path:
            u=bytes(a);used[u]+=1
            j=z+dict(U=-5,D=5,L=-1,R=1)[m]
            a[z],a[j]=a[j],a[z];z=j
            g[u][bytes(a)]=m
    q=deque([(bytes(b),'')]);seen={bytes(b)}
    while q:
        u,path=q.popleft()
        if u==bytes(range(25)):
            check(replay(b,path),path)
            return path,sum(v>1 and k!=bytes(b) for k,v in used.items())
        for v,m in g[u].items():
            if v not in seen:q.append((v,path+m));seen.add(v)
    raise ValueError('no path')
def audit(base,docs):
    b=boards(base,'uniform4096');paths=defaultdict(set)
    for n in ['long','timing','fixed']:
        for a in csv.DictReader((docs/(n+'-raw.csv')).open()):
            paths[int(a['case'])].update([a['original'],a['path']])
    for f in [base/'witnesses.csv',docs/'corner-best.csv']:
        for a in csv.DictReader(f.open()):
            if int(a['case']) in paths:paths[int(a['case'])].add(a['path'])
    counts=Counter()
    for i,p in sorted(paths.items()):
        z,shared=combine(b[i],p)
        gain=min(map(len,p))-len(z)
        counts.update(dict(boards=1,paths=len(p),multi=int(len(p)>1),shared=int(shared>0),improved=int(gain>0),saved=gain))
        if gain:print(i,gain,z)
    print(counts)
if __name__=='__main__':audit(repo/'benchmarks/uniform',repo/'docs/research')
