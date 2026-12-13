import csv,sys,json
from pathlib import Path
from collections import defaultdict,Counter
from score_sequence_pair import replay
root=Path(sys.argv[1]);seeds={}
for line in Path(sys.argv[2]).read_text().splitlines():
    s,m,i,d,p,*b=line.split();seeds[s,m,int(i)]=(int(d),p,tuple(map(int,b)))
assert len(seeds)==1292
modes=('direct','one','beam','overlap','beamlong');budgets=(1,5,50)
rows={};stats=defaultdict(Counter);changes=[]
for f in sorted(root.glob('shard_*.csv')):
    for r in csv.DictReader(f.open()):
        k=r['suite'],r['seed_mode'],int(r['case']);d,p,b=seeds[k];m=r['mode'];ms=int(r['budget_ms']);n=int(r['length'])
        assert m in modes and ms in budgets and (*k,m,ms) not in rows
        assert int(r['known_optimal'])==d and tuple(map(int,r['board'].split()))==b and int(r['seed_length'])==len(p) and len(r['path'])==n<=len(p) and (len(p)-n)%2==0 and (d<0 or n>=d)
        replay(b,r['path']);rows[*k,m,ms]=n
        assert int(r['generated'])==int(r['unique'])+int(r['duplicate'])
        v=stats[m,ms];v['cases']+=1;v['improved']+=n<len(p);v['gain']+=len(p)-n
        v['new_exact']+=d>=0 and n==d and len(p)!=d;v['nonoptimal_or_unknown']+=d<0 or len(p)>d
        sec=float(r['seconds']);v['seconds']+=sec;v['max_seconds']=max(v['max_seconds'],sec);v['over_budget']+=sec>ms/1000
        for field in ('expanded','generated','duplicate','unique','discarded','strict_calls'):v[field]+=int(r[field])
        if n<len(p):changes.append(dict(suite=k[0],seed_mode=k[1],case=k[2],mode=m,budget_ms=ms,gain=len(p)-n))
assert set(rows)=={(*k,m,ms) for k in seeds for m in modes for ms in budgets}
out={}
for (m,ms),v in sorted(stats.items()):
    pairs=[(rows[*k,m,ms],rows[*k,'direct',ms]) for k in seeds]
    out[f'{m}/{ms}']={**v,'wtl_vs_direct':[sum(a<b for a,b in pairs),sum(a==b for a,b in pairs),sum(a>b for a,b in pairs)]}
print(json.dumps(dict(metrics=out,changes=changes),indent=2))
