"""Replay every witness and compare single logical CPU policies at fixed cutoffs."""
import csv,sys,statistics
from pathlib import Path
from score_long_hard import replay,repo

IDS=(156,229,272,318,443,4,17,18,183,198,205,343)
GROUPS={'Rev8':('rev',),'DFS':('dfs',),'R70':('r70r','r70d'),'D80':('d80r','d80d')}
NICE=dict(rev=0,dfs=0,r70r=0,r70d=4,d80r=6,d80d=0)

def check(ok,tag):
    if not ok:raise ValueError(tag)

def load(path,ids=IDS):
    refs={}
    for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if line.strip() and not line.startswith('#'):
            i,d,*b=map(int,line.split());refs[i]=(d,b)
    data={}
    root=Path(path)
    for f in ([root] if root.is_file() else sorted(root.rglob('*.csv'))):
        with f.open() as file:
            for r in csv.DictReader(file):
                i=int(r['case']);m=r['mode'];k=i,m
                check(i in ids and m in NICE and k not in data,k)
                d,b=refs[i];t=float(r['elapsed']);s=float(r['split_at'])
                u=int(r['length']);l=int(r['lower']);cost=float(r['post_cpu'])
                check(r['found']=='1' and int(r['budget'])==300 and int(r['gate'])==6,k)
                check(0<t<=302 and 0<=cost<=t+.2 and 0<=l<=d<=u and int(r['reference'])==d,k)
                check((l==u)==bool(int(r['certified'])) and len(r['path'])==u and replay(b,r['path']),k)
                ev=[(float(a),int(n)) for a,n in (x.split(':') for x in r['events'].split(';') if x)]
                check(ev and ev[-1][1]==u and all(0<=a<=t+.02 and n>=d and (n-d)%2==0 for a,n in ev),k)
                check(all(a<=c and n>p for (a,n),(c,p) in zip(ev,ev[1:])),k)
                if s>=0:
                    hi=int(r['pre_length']);lo=int(r['pre_lower'])
                    check(30<=s<=min(t,298.01) and 0<hi-lo<=6 and lo<=l and u<=hi,k)
                    check(len(r['pre_path'])==hi and replay(b,r['pre_path']) and min(n for a,n in ev if a<=s)==hi,k)
                    check(int(r['nice'])==NICE[m] and cost<=t-s+.2,k)
                else:check(s==-1 and not r['pre_path'] and cost==0,k)
                r.update(trace=ev,s=s,d=d,u=u,l=l,cost=cost,t=t)
                data[k]=r
    check(len(data)==len(ids)*len(NICE),'incomplete')
    for i in ids:
        a=data[i,'rev'];s=a['s'];cpus=set()
        for modes in GROUPS.values():
            rr=[data[i,m] for m in modes]
            check(len({r['cpu'] for r in rr})==1,i)
            cpus.add(rr[0]['cpu'])
            for r in rr:
                check(all(r[v]==a[v] for v in ('s','pre_forward_expanded','pre_length','pre_lower','pre_path')),i)
                if s<0:check(all(r[v]==a[v] for v in ('path','events','lower','expanded','cpu')),i)
                else:check([e for e in r['trace'] if e[0]<=s]==[e for e in a['trace'] if e[0]<=s],i)
            if s>=0:check(sum(r['cost'] for r in rr)<=max(r['t'] for r in rr)-s+.5,(i,'CPU budget'))
        check(len(cpus)==(4 if s>=0 else 1),i)
    return data

def metrics(data,i,policy):
    rr=[data[i,m] for m in GROUPS[policy]]
    events=sorted(e for r in rr for e in r['trace'])
    best=min(rr,key=lambda r:r['u'])
    d=best['d'];upper=best['u'];lower=max(r['l'] for r in rr)
    check(lower<=d<=upper,(i,policy))
    result=dict(case=i,policy=policy,ref=d,split=best['s'],length=upper,lower=lower,
                proof=int(lower==upper),extra=upper-d,
                first=next((t for t,n in events if n==d),None),
                cpu=sum(r['cost'] for r in rr),path=best['path'])
    for t in (30,60,120,180,240,300):
        result['at'+str(t)]=min(n for a,n in events if a<=t)
    return result

def report(data,ids=IDS):
    for p in GROUPS:
        rr=[metrics(data,i,p) for i in ids]
        print(p,'proof',sum(r['proof'] for r in rr),'extra',sum(r['extra'] for r in rr),
              'capped',round(statistics.mean(r['first'] if r['first'] is not None else 300 for r in rr),2))
        for t in (30,60,120,180,240,300):
            ex=[r['at'+str(t)]-r['ref'] for r in rr]
            print(t,ex.count(0),sum(ex))
    for i in ids:
        rr=[metrics(data,i,p) for p in GROUPS]
        print(i,rr[0]['ref'],round(rr[0]['split'],1),*[f"{r['length']}/{r['lower']}@{round(r['first'],1) if r['first'] is not None else '-'}" for r in rr])
# Diagnostic only: original pilot pinned the wrong pairs. Regroup by
# actual affinity, never count the mislabeled pairs as intended treatments.
def use_pilot_groups():
    global GROUPS
    GROUPS={'Rev8':('rev',),'DFS':('d80d',),'R50':('r70r','dfs'),'R39':('d80r','r70d')}

if __name__=='__main__':
    if sys.argv[1]=='--pilot':
        use_pilot_groups()
        sys.argv.pop(1)
    ids=list(map(int,sys.argv[2].split(','))) if len(sys.argv)>2 else IDS
    report(load(sys.argv[1],ids),ids)
