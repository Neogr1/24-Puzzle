#!/usr/bin/env python3
import csv,sys,collections,json
from pathlib import Path
from score_sequence_pair import prepare,replay
def score(root,plan):
    seeds={}
    for l in plan.read_text().splitlines():
        s,m,i,d,p,*b=l.split();seeds[s,m,int(i)]=(int(d),p,tuple(map(int,b)))
    rows={};improvements=[];stats=collections.defaultdict(collections.Counter)
    for f in sorted(root.glob('shard_*.csv')):
        for r in csv.DictReader(f.open()):
            k=r['suite'],r['seed_mode'],int(r['case']);d,p,b=seeds[k];m=r['mode'];key=(*k,m)
            assert m in ('inc_subpath','axis_cache_residual','progressive_subpath','progressive_residual','portfolio') and key not in rows
            n=int(r['length']);assert tuple(map(int,r['board'].split()))==b and d==int(r['known_optimal'])
            assert int(r['seed_length'])==len(p) and n<=len(p) and (len(p)-n)%2==0 and (m=='portfolio' or len(p)-n<=2) and len(r['path'])==n and (d<0 or n>=d)
            replay(b,r['path'])
            if m.endswith('residual') and n<len(p):
                delta=[collections.Counter(p)[c]-collections.Counter(r['path'])[c] for c in 'LRUD']
                assert delta in ([1,1,0,0],[0,0,1,1])
            if r['residual']!='none':
                rb=list(map(int,r['residual'].split()));assert sorted(rb)==list(range(25)) and rb[24]==24
            rows[key]=n
            if n<len(p): improvements.append({'suite':k[0],'seed':k[1],'case':k[2],'mode':m,'old':len(p),'new':n,'known':d})
            v=stats[r['suite'],r['seed_mode'],m];v['cases']+=1;v['improved']+=n<len(p);v['seed_length']+=len(p);v['length']+=n;v['seconds']+=float(r['seconds'])
            for field in ('deletes','legal','candidates','windows','nodes','capped','cache_hits','cache_writes','axis_prunes'):v[field]+=int(r[field])
    assert set(rows)=={(*k,m) for k in seeds for m in ('inc_subpath','axis_cache_residual','progressive_subpath','progressive_residual','portfolio')}
    paired={}
    for mode in ('progressive_subpath','progressive_residual','portfolio'):
        baseline='inc_subpath' if mode.endswith('subpath') else 'axis_cache_residual'
        for suite in ('korf50','own_uniform100'):
            for seed in ('warm2','mix3'):
                keys=[k for k in seeds if k[:2]==(suite,seed)]
                diffs=[rows[(*k,mode)]-(min(rows[(*k,'inc_subpath')],rows[(*k,'axis_cache_residual')]) if mode=='portfolio' else rows[(*k,baseline)]) for k in keys]
                paired['/'.join((suite,seed,mode))]=[sum(x<0 for x in diffs),sum(x==0 for x in diffs),sum(x>0 for x in diffs)]
    print(json.dumps({'paired_wtl':paired,'improvements':improvements,'metrics':{'/'.join(k):dict(v) for k,v in sorted(stats.items())}},indent=2))
if __name__=='__main__':
    mode,a,b=sys.argv[1:];(prepare if mode=='prepare' else score)(Path(a),Path(b))
