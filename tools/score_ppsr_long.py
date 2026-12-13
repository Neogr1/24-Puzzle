import csv,sys,json,collections
from pathlib import Path
from score_sequence_pair import replay,prepare
def make(old,public,output):
    prepare(old,output)
    rows=[]
    for mode in ('mix3','mix3wide'):
        seen=set()
        for f in sorted((public/'deepcubea496_5s').glob(mode+'_*.csv')):
            for r in csv.DictReader(f.open()):
                i=int(r['case']);b=tuple(map(int,r['board'].split()));p=r['path'];d=int(r['known_optimal'])
                assert i not in seen and int(r['found']) and len(p)==int(r['length'])>=d
                seen.add(i);replay(b,p)
                rows.append(f'deepcubea496 {mode} {i} {d} {p} '+' '.join(map(str,b))+'\n')
        assert len(seen)==496
    with output.open('a') as f:f.writelines(rows)
def score(plan,results):
    seeds={}
    for l in plan.read_text().splitlines():
        s,m,i,d,p,*b=l.split();seeds[s,m,int(i)]=(int(d),p,tuple(map(int,b)))
    assert len(seeds)==1292
    modes=('strict14','overlap22','equal22','long30')
    stats=collections.defaultdict(collections.Counter);seen=set()
    for r in csv.DictReader(results.open()):
        k=r['suite'],r['seed_mode'],int(r['case']);d,p,b=seeds[k];m=r['mode'];key=(*k,m)
        assert key not in seen and m in modes
        seen.add(key);n=int(r['length']);assert tuple(map(int,r['board'].split()))==b and int(r['known_optimal'])==d
        assert int(r['seed_length'])==len(p) and len(r['path'])==n<=len(p) and (len(p)-n)%2==0 and (d<0 or n>=d)
        replay(b,r['path'])
        v=stats[(*k[:2],m)];v['cases']+=1;v['improved']+=n<len(p);v['gain']+=len(p)-n;v['max_gain']=max(v['max_gain'],len(p)-n)
        v['seconds']+=float(r['seconds']);v['max_seconds']=max(v['max_seconds'],float(r['seconds']));v['applied']+=int(r['applied']);v['equal']+=int(r['equal']);v['probes']+=int(r['probes'])
        if d>=0:v['new_exact']+=n==d and len(p)!=d;v['seed_exact']+=len(p)==d
    assert seen=={(*k,m) for k in seeds for m in modes}
    print(json.dumps({'/'.join(k):dict(v) for k,v in sorted(stats.items())},indent=2))
if __name__=='__main__':
    mode,*args=sys.argv[1:]
    (make if mode=='prepare' else score)(*map(Path,args))
