import csv,sys,json
from pathlib import Path
from collections import defaultdict,Counter
from score_sequence_pair import replay
root=Path(sys.argv[1]);seeds={}
for line in Path(sys.argv[2]).read_text().splitlines():
    s,m,i,d,p,*b=line.split()
    if s=='deepcubea496':seeds[s,m,int(i)]=(int(d),p,tuple(map(int,b)))
assert len(seeds)==992
modes=('portfolio','slack','hybrid');rows={};stats=defaultdict(Counter)
for f in root.glob('shard_*.csv'):
    for r in csv.DictReader(f.open()):
        k=r['suite'],r['seed_mode'],int(r['case']);m=r['mode'];d,p,b=seeds[k];n=int(r['length'])
        assert m in modes and (*k,m) not in rows
        assert tuple(map(int,r['board'].split()))==b and int(r['known_optimal'])==d
        assert int(r['seed_length'])==len(p) and len(r['path'])==n<=len(p) and (len(p)-n)%2==0 and n>=d
        replay(b,r['path']);rows[*k,m]=n
        v=stats[k[1],m];v['cases']+=1;v['improved']+=n<len(p);v['gain']+=len(p)-n;v['new_exact']+=n==d and len(p)!=d
        v['seconds']+=float(r['seconds']);v['max_seconds']=max(v['max_seconds'],float(r['seconds']))
        for f in ('windows','nodes','capped'):v[f]+=int(r[f])
assert set(rows)=={(*k,m) for k in seeds for m in modes}
wtl={}
for m in modes:
    p=[(rows[*k,m],rows[*k,'portfolio']) for k in seeds]
    wtl[m]=[sum(a<b for a,b in p),sum(a==b for a,b in p),sum(a>b for a,b in p)]
print(json.dumps({'metrics':{'/'.join(k):dict(v) for k,v in sorted(stats.items())},'paired_wtl':wtl},indent=2))
