"""Audit bounded-query traces and score at comparable cutoffs."""
from pathlib import Path
import csv,sys,statistics
from collections import Counter
from score_long_hard import repo,replay
IDS=[410,229,318,156,443,205,272,198,32,38,39,43,19,24,27,80]
NAMES=['기본','4수','2수','2배 조건']
def check(x,k):
    if not x:raise ValueError(k)
def trace(r):
    choices,work={},{}
    for v in r['trace'].split(';'):
        if not v:continue
        if '=' in v:
            p,rest=v.split('=')
            choices[p]=[(a[0],*map(int,a[1:].split('/'))) for a in rest.split('|') if a]
        else:
            p,n=v.split('#');work[p]=int(n)
    return choices,work

def load(root):
    root=Path(root);out={};seeds={}
    for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if line.strip() and not line.startswith('#'):
            i,d,*b=map(int,line.split());seeds[i]=(d,b)
    for f in ([root] if root.is_file() else sorted(root.rglob('*.csv'))):
        with f.open() as fp:
            for a in csv.DictReader(fp):
                for k in ('case','mode','ref','target','cpu','seconds','cap','nodes','eval','hits','probes','L','R','U','D'):a[k]=int(a[k])
                a['elapsed']=float(a['elapsed'])
                i,m=a['case'],a['mode'];key=(i,m)
                check(i in IDS and m in range(4) and key not in out,key)
                ref,b=seeds[i]
                check(a['ref']==a['target']==ref,key)
                check(a['cap']==600000000 and a['seconds']==360 and 0<a['elapsed']<362,key)
                check(0<a['nodes']<=a['cap'] and a['nodes']<=a['eval']<=4*a['nodes'],key)
                if a['status']=='found':
                    check(len(a['path'])==ref and replay(b,a['path']),key)
                else:
                    check(not a['path'] and a['status']==('cap' if a['nodes']==a['cap'] else 'timeout'),key)
                    if a['status']=='timeout':check(a['elapsed']>=360,key)
                z=b.index(24)
                legal={m for m,bad in zip('LRUD',[z%5==0,z%5==4,z<5,z>=20]) if not bad}
                seq=a['order']
                check(set(seq)<=legal and len(set(seq))==len(seq),key)
                check(all(a[x]>=0 and (x in seq or a[x]==0) for x in 'LRUD'),key)
                check(0<=a['probes']<=a['nodes'] and (m or not a['probes']),key)
                # Root and its probe work precede all root branches.
                diff=a['nodes']-sum(a[x] for x in 'LRUD')
                check(1<=diff<=1+a['probes'],key)
                if a['path']:check(a['path'][0] in seq and a[a['path'][0]]>0,key)
                choices,work=trace(a)
                check(''.join(x[0] for x in choices[''])==seq,key)
                for x in 'LRUD':check(work.get(x,0)==a[x],key)
                for p,ls in choices.items():
                    baseline=sorted(ls,key=lambda x:(x[1],'LRUD'.index(x[0])))
                    vals=sorted([x[2] for x in ls],reverse=True)
                    if m and len(ls)>1 and (m!=3 or vals[0]>=2*vals[1]):
                        baseline.sort(key=lambda x:-x[2])
                    check(ls==baseline,(key,p))
                out[key]=a
    for i in IDS:check(len({out[i,m]['cpu'] for m in range(4)})==4,i)
    return out

def success(r,cap):return r['status']=='found' and r['nodes']<=cap
def limit(data,ids):
    return min([600000000]+[r['nodes'] for (i,m),r in data.items() if i in ids and r['status']=='timeout'])
def score(data):
    cap=limit(data,IDS)
    print('Common cap',cap,'status',Counter(r['status'] for r in data.values()))
    for n in sorted({cap,*[x*1000000 for x in (25,50,100,200,300,400,500,600) if x*1000000<=cap]}):
        print(n,[sum(success(data[i,m],n) for i in IDS) for m in range(4)])
    for m in range(4):
        a=[data[i,m] for i in IDS]
        print(NAMES[m],'observed',[r['case'] for r in a if r['status']=='found'],'capped mean',round(statistics.mean(min(r['nodes'],cap) for r in a)), 'nodes/s median',round(statistics.median(r['nodes']/r['elapsed'] for r in a)))
    for i in IDS:
        print(i,*[f"{r['nodes']/1e6:.2f}M/{r['elapsed']:.1f}s"+('' if r['status']=='found' else '*') for r in [data[i,m] for m in range(4)]])
if __name__=='__main__':
    score(load(sys.argv[1]))
