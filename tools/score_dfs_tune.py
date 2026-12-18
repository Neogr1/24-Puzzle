"""Audit bounded-query traces and score at comparable cutoffs."""
from pathlib import Path
import csv,sys,statistics
from collections import Counter
from score_long_hard import load_seeds,replay
IDS=[229,318,156,272,443,183,198,205,343,153]
CONFIG=[(4,4),(2,4),(3,4),(5,4),(6,4),(4,2),(4,8),(4,16)]
NAMES=[f'd{d}w{w}' for d,w in CONFIG]
def check(x,k):
    if not x:raise ValueError(k)
def load(root):
    root=Path(root);out={};seeds=load_seeds()
    for f in ([root] if root.is_file() else sorted(root.rglob('*.csv'))):
        with f.open() as fp:
            for a in csv.DictReader(fp):
                for k in ('case','mode','ref','target','cpu','seconds','cap','nodes','eval','hits','depth','weight','probes','L','R','U','D'):a[k]=int(a[k])
                a['elapsed']=float(a['elapsed'])
                i,m=a['case'],a['mode'];key=(i,m)
                check(i in IDS and m in range(8) and key not in out,key)
                check((a['depth'],a['weight'])==CONFIG[m],key)
                ref,b,seed=seeds[i]
                check(a['ref']==a['target']==ref==len(seed)-2,key)
                check(a['cap']==450000000 and a['seconds']==360 and 0<a['elapsed']<362,key)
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
                check(0<=a['probes']<=a['nodes'],key)
                # Root and its probe work precede all root branches.
                diff=a['nodes']-sum(a[x] for x in 'LRUD')
                check(1<=diff<=1+a['probes'],key)
                if a['path']:check(a['path'][0] in seq and a[a['path'][0]]>0,key)
                out[key]=a
    for i in IDS:
        for j in (0,4):check(len({out[i,m]['cpu'] for m in range(j,j+4)})==4,i)
    return out

def success(r,cap):return r['status']=='found' and r['nodes']<=cap
def limit(data,ids):
    return min([450000000]+[r['nodes'] for (i,m),r in data.items() if i in ids and r['status']=='timeout'])
def score(data):
    cap=limit(data,IDS)
    print('Common cap',cap,'status',Counter(r['status'] for r in data.values()))
    for n in sorted({cap,*[x*1000000 for x in (25,50,100,200,300,400,500,600) if x*1000000<=cap]}):
        print(n,[sum(success(data[i,m],n) for i in IDS) for m in range(8)])
    for m in range(8):
        a=[data[i,m] for i in IDS]
        print(NAMES[m],'observed',[r['case'] for r in a if r['status']=='found'],'capped mean',round(statistics.mean(min(r['nodes'],cap) for r in a)), 'nodes/s median',round(statistics.median(r['nodes']/r['elapsed'] for r in a)))
    for i in IDS:
        print(i,*[f"{r['nodes']/1e6:.2f}M/{r['elapsed']:.1f}s"+('' if r['status']=='found' else '*') for r in [data[i,m] for m in range(8)]])
if __name__=='__main__':
    score(load(sys.argv[1]))
