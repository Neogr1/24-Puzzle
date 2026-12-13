#!/usr/bin/env python3
import csv,sys,collections,json
from pathlib import Path
def replay(b,p):
    b=list(b);z=b.index(24)
    for m in p:
        q=z+{'L':-1,'R':1,'U':-5,'D':5}[m]
        assert 0<=q<25 and (m not in 'LR' or q//5==z//5)
        b[z],b[q]=b[q],b[z];z=q
    assert b==list(range(25))
def prepare(root,out):
    rows={}
    for suite in ('korf50','own_uniform100'):
        for mode in ('warm2','mix3'):
            for f in sorted((root/(suite+'_5s')).glob(mode+'_*.csv')):
                for r in csv.DictReader(f.open()):
                    i=int(r['case']);b=tuple(map(int,r['board'].split()));p=r['path']
                    assert len(p)==int(r['length']) and int(r['found']);replay(b,p)
                    k=(suite,mode,i);assert k not in rows
                    rows[k]=(int(r['known_optimal']),p,b)
    assert len(rows)==300
    out.write_text(''.join(f'{s} {m} {i} {d} {p} '+ ' '.join(map(str,b))+'\n' for (s,m,i),(d,p,b) in sorted(rows.items())))
def score(root,plan):
    seeds={}
    for l in plan.read_text().splitlines():
        s,m,i,d,p,*b=l.split();seeds[s,m,int(i)]=(int(d),p,tuple(map(int,b)))
    rows={};stats=collections.defaultdict(collections.Counter)
    for f in sorted(root.glob('shard_*.csv')):
        for r in csv.DictReader(f.open()):
            k=r['suite'],r['seed_mode'],int(r['case'])
            d,p,b=seeds[k];m=r['mode'];key=(*k,m);assert m in ('greedy','sa') and key not in rows
            n=int(r['length']);assert tuple(map(int,r['board'].split()))==b and d==int(r['known_optimal'])
            assert int(r['seed_length'])==len(p) and n in (len(p),len(p)-2) and len(r['path'])==n and (d<0 or n>=d)
            replay(b,r['path'])
            assert int(r['accepted'])<=int(r['legal'])<=int(r['attempts']) and int(r['legal_deletes'])<=int(r['deletes'])
            assert all(collections.Counter(r['path'])[c]>=int(r['lower_'+c.lower()]) for c in 'LRUD')
            if n<len(p):
                delta=[collections.Counter(p)[c]-collections.Counter(r['path'])[c] for c in 'LRUD']
                assert delta in ([1,1,0,0],[0,0,1,1])
            rows[key]=n
            v=stats[r['suite'],r['seed_mode'],m];v['cases']+=1;v['improved']+=n<len(p);v['seed_length']+=len(p);v['length']+=n
            v['seconds']+=float(r['seconds']);v['eligible']+=int(r['feasible_axes'])>0;v['legal_seed']+=int(r['legal_deletes'])>0
            for f2 in ('deletes','legal_deletes','attempts','legal','accepted'):v[f2]+=int(r[f2])
            if int(r['best_energy'])>=0:
                v['residual_count']+=1;v['residual_sum']+=int(r['best_energy'])
    assert set(rows)=={(*k,m) for k in seeds for m in ('greedy','sa')}
    print(json.dumps({'/'.join(k):dict(v) for k,v in sorted(stats.items())},indent=2))
if __name__=='__main__':
    mode,a,b=sys.argv[1:];(prepare if mode=='prepare' else score)(Path(a),Path(b))
