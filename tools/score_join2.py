"""Check exact pairing, trajectories, build time and resource use for the Join5 experiments."""
import csv,random,statistics as st,sys
from collections import Counter
from pathlib import Path
from score_tail import readlines,repo,wtl,check,replay
fields='case ref group shard mode slot cpu spent checkpoint elapsed lb expanded rss radius build states offset passes hit depth first mid path'.split()
def data(kind):
    if kind=='budget':return ([],readlines('uniform/fourth496')[96:224])
    if kind=='local':return ([],readlines('uniform/fourth496')[:96])
    return (readlines('deepcubea496')[:128] if kind=='radius' else [],readlines('uniform/live496')[128:256])
def variants(kind):
    if kind=='budget':return ('base','save12','pace','even')
    return ('base','r6','r8','r12') if kind=='radius' else ('base','save8','save12','alternate')
def ci(d,workers):
    means=[st.mean(d[j::workers]) for j in range(workers)]
    rng=random.Random(20261221)
    boot=sorted(sum(rng.choices(means,k=workers))/workers for _ in range(10000))
    return round(boot[249],6),round(boot[9749],6)
def columns(kind):
    return fields[:-3]+['unit']+fields[-3:] if kind=='budget' else fields
def audit(src,kind):
    fields=columns(kind)
    modes=variants(kind);local=kind in ('local','budget');workers=8 if local else 16
    bs={}
    for g,ls in enumerate(data(kind)):
        for j,l in enumerate(ls):
            i,ref,*b=map(int,l.split());bs[g,i]=j,ref,b
    prior={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'benchmarks/uniform/bounds.csv').open()) if int(a['id'])<=2048}
    rows={}
    files=sorted(src.rglob('study-*.csv')) if local else sorted(src.glob('**/'+kind+'/study-*.csv'))
    for f in files:
        for line in csv.reader(f.open()):
            if line==fields:continue
            check(len(line)==len(fields),f)
            a=dict(zip(fields,line));g,i,m=int(a['group']),int(a['case']),a['mode'];k=g,i,m
            j,ref,b=bs[g,i];slot=int(a['slot'])
            check(k not in rows and ref==int(a['ref']) and int(a['shard'])==j%workers,k)
            check(0<=slot<4 and modes[(slot+j//workers+j%workers+g)%4]==m,k)
            check(all(replay(b,a[x]) for x in ('first','mid','path')),k)
            n=len(a['path']);lo,hi=prior[i] if g else (ref,ref)
            check(n<=len(a['mid'])<=len(a['first']) and max(lo,int(a['lb']))<=min(hi,n) and (n-lo)%2==0,k)
            t=float(a['elapsed']);hit=float(a['hit']);depth=int(a['depth'])
            check(0<float(a['spent'])<=t<7 and 0<float(a['checkpoint'])<=t and 0<=float(a['build'])<=t,k)
            r=int(a['radius']);check(r==int(m[1:] if m.startswith('r') else 10),k)
            if hit<0:check(depth==-1 and hit==-1 and (m=='alternate' or n==len(a['mid'])),k)
            else:check(0<=depth<=r and int(a['passes'])>0 and hit<=t and n<len(a['first']),k)
            check(-1<=int(a['offset'])<=4 and (int(a['states'])==0)==(int(a['offset'])==-1),k)
            a['n']=n;rows[k]=a
    check(len(rows)==4*len(bs),('size',len(rows),kind))
    for g,i in bs:
        r=[rows[g,i,m] for m in modes]
        shared=['first','spent','lb','cpu']
        if kind=='budget':shared+=['unit']
        if kind=='radius':shared+=['mid','checkpoint','offset']
        for x in shared:
            if x=='offset' and any(a[x]=='-1' for a in r):continue
            check(len({a[x] for a in r})==1,(g,i,x))
    return rows,bs
def study(src,dest,kind):
    fields=columns(kind)
    rows,bs=audit(src,kind);modes=variants(kind)
    folder=dest/kind;folder.mkdir(parents=True,exist_ok=True)
    for g,name in enumerate(('public','random')):
        ids=[i for x,i in bs if x==g]
        if not ids:continue
        with (folder/f'study-{name}.csv').open('w') as f,(folder/f'lengths-{name}.csv').open('w') as t:
            w=csv.DictWriter(f,fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
            z=csv.writer(t,lineterminator='\n');z.writerow(['case','ref','first',*modes])
            for i in ids:
                r=[rows[g,i,m] for m in modes];w.writerows(r)
                z.writerow([i,r[0]['ref'],len(r[0]['first']),*[a['n'] for a in r]])
        ref=[rows[g,i,'base'] for i in ids]
        print(kind,name,len(ids),'first',st.mean(len(a['first']) for a in ref),'base checkpoint median',st.median(float(a['checkpoint']) for a in ref))
        for m in modes:
            rr=[rows[g,i,m] for i in ids]
            d=[b['n']-a['n'] for b,a in zip(ref,rr)]
            avg=lambda x:round(st.mean(x),5)
            times=[float(a['elapsed']) for a in rr]
            print(m,avg(a['n'] for a in rr),'exact',sum(a['n']==int(a['ref']) for a in rr),'vs base',wtl(d),ci(d,8 if kind in ('local','budget') else 16),'max/late',max(times),sum(t>5 for t in times))
            print('mid mean',avg(len(a['mid']) for a in rr),'hit depth',Counter(int(a['depth']) for a in rr if a['depth']!='-1'),'no pass',sum(a['passes']=='0' for a in rr),'avg build ms',avg(float(a['build'])*1000 for a in rr),'avg states',avg(int(a['states']) for a in rr),'peak MiB',max(int(a['rss']) for a in rr)/1024)
            if m!='base' and kind!='radius':
                print('by base remaining',[(z,wtl([v for v,a in zip(d,ref) if (float(a['checkpoint'])>=3.5)==z])) for z in (True,False)])
if __name__=='__main__':
    for kind in (sys.argv[3:] or ['radius','timing']):study(Path(sys.argv[1]),Path(sys.argv[2]),kind)
