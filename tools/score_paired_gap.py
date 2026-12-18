"""Compare paired cold runs. The two policy outputs share the full search prefix."""
from pathlib import Path
from score_long_hard import replay
from collections import Counter
import csv, math, sys

def require(ok, why):
    if not ok: raise ValueError(why)

def validate_pair(root, ids, budget, gate=6, earliest=30):
    repo=Path(__file__).resolve().parent
    if not (repo/'benchmarks').is_dir():repo=repo.parent
    ref={}
    for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if not line or line.startswith('#'):continue
        i,d,*b=map(int,line.split());ref[i]=(d,b)
    rows={}
    for f in Path(root).rglob('*.csv'):
        with f.open() as src:
            r,=csv.DictReader(src)
        i=int(r['case']);mode=r['mode'];d,b=ref[i]
        require(i in ids and mode in ('rev8long','gap') and (i,mode) not in rows,'unexpected or duplicate row')
        upper=int(r['length']);low=int(r['lower']);elapsed=float(r['elapsed'])
        require(int(r['reference'])==d and int(r['budget'])==budget and int(r['gate'])==gate,'configuration')
        require(0<=low<=d<=upper and 0<=elapsed<=budget+2 and r['found']=='1','bounds/time')
        require(len(r['path'])==upper and replay(b,r['path']),'invalid witness')
        require(int(r['certified'])==int(low==upper),'certification')
        events=[(float(t),int(n)) for t,n in (x.split(':') for x in r['events'].split(';') if x)]
        require(events and events[-1][1]==upper and all(0<=t<=elapsed+.02 and n>=d for t,n in events),'events')
        require(all(t<=s and n>m for (t,n),(s,m) in zip(events,events[1:])),'event order')
        split=float(r['split_at']);pre=int(r['pre_length']);pl=int(r['pre_lower'])
        if split>=0:
            require(earliest<=split<=elapsed and 0<pre-pl<=gate and pl<=low and upper<=pre,'bad switch')
            require(len(r['pre_path'])==pre and replay(b,r['pre_path']),'split witness')
            require(min(n for t,n in events if t<=split+.00001)==pre,'lost split incumbent')
        else:require(split==-1 and not r['pre_path'] and pre==pl==-1,'invalid no-split')
        r['trace']=events;rows[i,mode]=r
    require(len(rows)==2*len(ids),'missing data')
    pairs=[];totals=Counter()
    for i in ids:
        a,b=rows[i,'rev8long'],rows[i,'gap']
        for k in ('split_at','pre_length','pre_lower','pre_forward_expanded','pre_path'):
            require(a[k]==b[k],f'{i} mismatched {k}')
        split=float(a['split_at'])
        if split<0:
            for k in ('path','events','lower','length','cpu','expanded'):require(a[k]==b[k],'unshared no-switch')
        else:
            require(a['cpu']!=b['cpu'],'affinity')
            require([p for p in a['trace'] if p[0]<=split]==[p for p in b['trace'] if p[0]<=split],'unshared trace')
            totals['switches']+=1
        al,bl=int(a['length']),int(b['length'])
        totals['win' if bl<al else 'loss' if bl>al else 'tie']+=1
        for r in (a,b):
            m=r['mode'];d=int(r['reference'])
            totals[m+'_extra']+=int(r['length'])-d
            totals[m+'_exact']+=int(r['length'])==d
            totals[m+'_proof']+=int(r['certified'])
        pairs.append((i,a,b))
    print('Paired cold comparison, totals',dict(totals))
    print('| Case | Ref | Split s | Gap | Rev8 length | Candidate length | Rev8 proof | Candidate proof |')
    print('|---:|---:|---:|---:|---:|---:|---:|---:|')
    for i,a,b in pairs:
        gap=int(a['pre_length'])-int(a['pre_lower'])
        print(f"| {i} | {a['reference']} | {a['split_at']} | {gap} | {a['length']} | {b['length']} | {a['certified']} | {b['certified']} |")
    print()
    print('| Seconds | Rev8 exact | Candidate exact | Rev8 extra | Candidate extra | Shorter | Same | Longer |')
    print('|---:|---:|---:|---:|---:|---:|---:|---:|')
    for t in sorted({s for s in [30,60,120,180,240,budget] if s<=budget}):
        def excess(row):
            values=[n for when,n in row['trace'] if when<=t]
            return min(values)-int(row['reference']) if values else None
        extra=[(excess(a),excess(b)) for _,a,b in pairs]
        if any(x is None or y is None for x,y in extra):
            print(f'| {t} | incomplete | incomplete | n/a | n/a | n/a | n/a | n/a |')
            continue
        x,y=zip(*extra)
        print(f'| {t} | {x.count(0)} | {y.count(0)} | {sum(x)} | {sum(y)} | '
              f'{sum(b<a for a,b in extra)} | {sum(b==a for a,b in extra)} | {sum(b>a for a,b in extra)} |')
    print()
    print('| Case | Rev8 first exact (s) | Candidate first exact (s) | Rev8 certified (s) | Candidate certified (s) |')
    print('|---:|---:|---:|---:|---:|')
    for i,a,b in pairs:
        def first(r):
            return next((f'{t:.3f}' for t,n in r['trace'] if n==int(r['reference'])), 'n/a')
        def proof(r):
            return f"{float(r['elapsed']):.3f}" if int(r['certified']) else 'n/a'
        print(f'| {i} | {first(a)} | {first(b)} | {proof(a)} | {proof(b)} |')
    return pairs
if __name__=='__main__':
    validate_pair(sys.argv[1],list(map(int,sys.argv[2].split(','))),int(sys.argv[3]),*map(int,sys.argv[4:]))
