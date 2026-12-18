"""Recheck all witnesses, shared histories and cutoff metrics for gate_sweep."""
from pathlib import Path
from score_long_hard import replay, repo
import csv,sys,statistics

MODES=('rev8long','gate6','gate8')
CASES=[4,153,156,229,272,318,364,420,443,6,48,73,1,10,17,18]
def check(cond,detail):
    if not cond:raise ValueError(detail)
def read(root,ids=CASES,budget=300):
    refs={}
    for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if line.strip() and not line.startswith('#'):
            i,d,*b=map(int,line.split());refs[i]=d,b
    rows={}
    files=[Path(root)] if Path(root).is_file() else sorted(Path(root).rglob('*.csv'))
    for f in files:
        with f.open() as data:
            for r in csv.DictReader(data):
                i=int(r['case']);mode=r['mode'];d,b=refs[i]
                check(i in ids and mode in MODES and (i,mode) not in rows,(i,mode))
                gate=int(r['gate']);u=int(r['length']);l=int(r['lower'])
                t=float(r['elapsed']);s=float(r['split_at'])
                check(gate==dict(zip(MODES,[0,6,8]))[mode] and int(r['budget'])==budget and 0<t<=budget+2,f)
                check(int(r['reference'])==d and r['found']=='1' and 0<=l<=d<=u and int(r['certified'])==(u==l),f)
                check(len(r['path'])==u and replay(b,r['path']),f)
                ev=[(float(a),int(n)) for a,n in [x.split(':') for x in r['events'].split(';') if x]]
                check(ev and ev[-1][1]==u and all(0<=a<=t+.01 and n>=d and (n-d)%2==0 for a,n in ev),f)
                check(all(a<=b0 and x>y for (a,x),(b0,y) in zip(ev,ev[1:])),f)
                if s!=-1:
                    pre=int(r['pre_length']);low=int(r['pre_lower'])
                    check(gate and 30<=s<=min(t,budget-1.99) and 0<pre-low<=gate and low<=l and u<=pre,f)
                    check(len(r['pre_path'])==pre and replay(b,r['pre_path']) and min(n for a,n in ev if a<=s)==pre,f)
                else:check(not r['pre_path'] and r['pre_length']==r['pre_lower']=='-1',f)
                r['trace']=ev;r['s']=s;r['d']=d;rows[i,mode]=r
    check(len(rows)==len(ids)*3,'missing rows')
    for i in ids:
        base,x,y=[rows[i,m] for m in MODES]
        check(base['s']==-1 and (x['s']==-1 or 0<=y['s']<=x['s']),i)
        for r in (x,y):
            if r['s']==-1:
                check(all(base[k]==r[k] for k in ('path','events','lower','cpu','expanded')),i)
            else:
                prefix=lambda q:[e for e in q['trace'] if e[0]<=r['s']]
                check(prefix(r)==prefix(base) and r['cpu']!=base['cpu'],i)
        if y['s']>=0 and int(y['pre_length'])-int(y['pre_lower'])<=6:
            check(all(x[k]==y[k] for k in ('path','events','lower','cpu','expanded','pre_path','s')),i)
        elif x['s']>=0:
            check(x['cpu']!=y['cpu'] and int(x['pre_forward_expanded'])>=int(y['pre_forward_expanded']),i)
    return rows

def report(rows,ids):
    print('Cases',ids)
    for t in (30,60,120,180,240,300):
        ex=[]
        for m in MODES:
            rr=[rows[i,m] for i in ids]
            a=[min(n for time,n in r['trace'] if time<=t)-r['d'] for r in rr]
            ex.append(a)
        print(t,'(exact,extra)',[(a.count(0),sum(a)) for a in ex], '8 better/worse than 6',[[i for i,x,y in zip(ids,ex[1],ex[2]) if (y-x)*k>0] for k in (-1,1)])
    for m in MODES:
        rr=[rows[i,m] for i in ids]
        print(m,'switches',sum(r['s']>=0 for r in rr),'proof',sum(int(r['certified']) for r in rr),'mean %',round(statistics.mean(100*(int(r['length'])-r['d'])/r['d'] for r in rr),4))
    for i in ids:
        print(i,rows[i,MODES[0]]['d'],*[('%g:%s/%s'%(rows[i,m]['s'],rows[i,m]['length'],rows[i,m]['lower'])) for m in MODES])
if __name__=='__main__':
    ids=list(map(int,sys.argv[2].split(','))) if len(sys.argv)>2 else CASES
    report(read(sys.argv[1],ids),ids)
