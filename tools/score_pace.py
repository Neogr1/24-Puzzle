"""Validate paired beam runs. Cluster both replicates at board level for intervals."""
import csv,sys,random,statistics as st,math
from pathlib import Path
from collections import Counter,defaultdict
from score_corner import repo,check,replay
modes=('orig','skip2','fit','tail')
cohorts=('public','quick')
fields='case ref rep shard mode cpu elapsed lower expanded path trace'.split()
def load(src,validation=False):
    names=('orig','fit','guard','keep') if validation else modes
    reps=range(1 if validation else 2)
    random_file='uniform/reserve496' if validation else 'uniform/quick496' 
    boards={};order={}
    for group,file in zip(cohorts,('deepcubea496',random_file)):
        for line in (repo/'benchmarks'/(file+'.txt')).read_text().splitlines():
            if not line.strip() or line.startswith('#'):continue
            i,d,*b=map(int,line.split())
            boards[group,i]=(d,b)
        order[group]=[i for g,i in boards if g==group]
        check(len(order[group])==496,group)
    bounds={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'benchmarks/uniform/bounds.csv').open())}
    rows={}
    for f in sorted(src.rglob('pace-*.csv')):
        if f.stem.split('-')[-1] not in names and not f.stem[-1].isdigit():continue
        for r in csv.reader(f.open()):
            if r==fields:continue
            check(len(r)==len(fields),f)
            a=dict(zip(fields,r));i,m,rep,ref=int(a['case']),a['mode'],int(a['rep']),int(a['ref'])
            g='quick' if ref==-1 else 'public'
            k=g,i,rep,m
            check(k not in rows and rep in reps and m in names,k)
            d,b=boards[g,i];n=len(a['path']);low=int(a['lower'])
            check(d==ref and replay(b,a['path']) and low<=n,k)
            check((order[g].index(i)-7*rep)%16==int(a['shard']),k)
            lo,hi=(d,d) if d>=0 else bounds[i]
            check(max(low,lo)<=min(hi,n) and (n-lo)%2==0,k)
            passes={};prev=0;last=0;total=0
            for j,part in enumerate(a['trace'].strip(';').split(';')):
                stage,width,start,stop,expanded,layers,length=part.split(':')
                s,w,e,l,v=map(int,(stage,width,expanded,layers,length));t,u=float(start),float(stop)
                check(s==j+int(m not in ('orig','keep') and j>0) and last<=t<=u<=float(a['elapsed'])+.00001,k)
                check(not prev or n<=v<=prev,k)
                if v:check(v>=n and (v-n)%2==0,k)
                cap=[512,2048,8192,32768][s] if s<4 else 65536
                if (m=='fit' and s>=3) or (m=='tail' and s>=4) or (m in ('guard','keep') and s==3):
                    check(w in (12288,16384,24576,32768,49152,65536) and w<=cap,k)
                else:check(w==cap,k)
                passes[s]=(w,t,u,e,l,v)
                total+=e;prev=v;last=u
            check(prev==n and total==int(a['expanded']),k)
            a['stages']=passes;a['n']=n;rows[k]=a
    check(len(rows)==3968*len(reps),len(rows))
    for g,i in boards:
        values=[]
        for p in reps:
            r=[rows[g,i,p,m] for m in names]
            check(len({a['cpu'] for a in r})==4,(g,i,p))
            values+=r
        check(max(int(a['lower']) for a in values)<=min(a['n'] for a in values),(g,i))
        check(len({a['shard'] for a in values})==len(reps),(g,i))
    return rows,order
def wtl(d):
    return (sum(x>0 for x in d),d.count(0),sum(x<0 for x in d),sum(d))
def diagnostic(src):
    for g in cohorts:
        boards_by_id=defaultdict(list)
        for (group,i,p,m),a in src.items():
            if group==g and m=='fit':
                other=src[g,i,p,'skip2']
                if 3 in a['stages'] and 3 in other['stages']:
                    boards_by_id[a['stages'][3][0],other['stages'][3][2]>=4.7].append(other['n']-a['n'])
        for k,v in sorted(boards_by_id.items()):print(g,'fit width, skip2 reached deadline',k,'W/T/L/net',wtl(v))
def score(src,dest):
    rows,order=load(src)
    diagnostic(rows)
    dest.mkdir(parents=True,exist_ok=True)
    rng=random.Random(20261221)
    for g,ids in order.items():
        print(g)
        for m in modes:
            with (dest/f'pace-{g}-{m}.csv').open('w') as f:
                w=csv.DictWriter(f,fields,extrasaction='ignore',lineterminator='\n')
                w.writeheader()
                for i in ids:
                    for p in (0,1):w.writerow(rows[g,i,p,m])
        with (dest/f'pace-{g}-summary.csv').open('w') as f:
            w=csv.writer(f,lineterminator='\n')
            w.writerow(['case','ref',*[m+str(p) for p in (0,1) for m in modes]])
            for i in ids:w.writerow([i,rows[g,i,0,'orig']['ref'],*[rows[g,i,p,m]['n'] for p in (0,1) for m in modes]])
        for m in modes:
            rr=[rows[g,i,p,m] for i in ids for p in (0,1)]
            t=sorted(float(a['elapsed']) for a in rr)
            print(m,'length means',*[round(st.mean(a['n'] for a in rr[p::2]),5) for p in (0,1)],round(st.mean(a['n'] for a in rr),5),'seconds mean/max/late',round(st.mean(t),4),max(t),sum(x>5 for x in t))
            if g=='public':
                print('error%, excess',round(100*st.mean(a['n']/int(a['ref'])-1 for a in rr),5),Counter(a['n']-int(a['ref']) for a in rr))
            print('repeat differences',sum(rows[g,i,0,m]['n']!=rows[g,i,1,m]['n'] for i in ids))
            for old in (['orig','skip2'] if m in ('fit','tail') else ['orig'] if m=='skip2' else []):
                d=[[rows[g,i,p,old]['n']-rows[g,i,p,m]['n'] for i in ids] for p in (0,1)]
                mean=[(x+y)/2 for x,y in zip(*d)]
                sample=sorted(sum(rng.choices(mean,k=len(ids)))/len(ids) for _ in range(10000))
                print('vs',old,'rep W/T/L/net',*[wtl(z) for z in d],'board avg',wtl(mean),'95%',round(sample[249],5),round(sample[9749],5),'both win/loss',sum(x>0 and y>0 for x,y in zip(*d)),sum(x<0 and y<0 for x,y in zip(*d)))
        explain(g,ids,rows)
def explain(g,ids,rows):
    groups=defaultdict(list);widths=Counter()
    for i in ids:
        for p in (0,1):
            a,b,c,d=[rows[g,i,p,m] for m in modes]
            for m,x in zip(modes,[a,b,c,d]):
                s=x['stages']
                if 3 in s:
                    widths[m,s[3][0]]+=1
                for j in (2,3,4):
                    if j in s:
                        before=s[0 if j==2 and m!='orig' else j-1][-1]
                        groups[m,j].append(before-s[j][-1])
            if 2 in a['stages'] and 2 in b['stages']:
                eq=a['stages'][2][-1]==b['stages'][2][-1]
                groups['equal8192',eq].append(a['n']-b['n'])
            if 3 in c['stages']:
                groups['fit vs skip2',c['stages'][3][0]].append(b['n']-c['n'])
            if 3 in b['stages'] and 3 in d['stages']:
                groups['tail vs skip2, same stage3',b['stages'][3][-1]==d['stages'][3][-1]].append(b['n']-d['n'])
    print('stage3 widths',widths)
    for k,v in groups.items():print(k,wtl(v))
    pairs=[(i,p) for i in ids for p in (0,1)]
    for m in modes:
        stage=defaultdict(list)
        for i,p in pairs:
            r=rows[g,i,p,m]
            seq=r['stages']
            for s,(w,t,u,e,l,v) in seq.items():
                prior=seq[s-1 if m=='orig' or s!=2 else 0][-1] if s else v
                stage[min(4,s)].append((u-t,max(0,prior-v),int(u>=4.7),e))
        print(m,'by stage (N, seconds, saved, reached deadline, expanded M)',{s:(len(z),round(sum(x[0] for x in z),1),sum(x[1] for x in z),sum(x[2] for x in z),round(sum(x[3] for x in z)/1e6,2)) for s,z in stage.items()})
    # Difference of paired lengths decomposes exactly into early and subsequent gains.
    for m,o,s in [('skip2','orig',2),('fit','skip2',2),('tail','skip2',3)]:
        z=[]
        for i,p in pairs:
            a,b=rows[g,i,p,o],rows[g,i,p,m]
            if s not in a['stages'] or s not in b['stages']:continue
            x,y=a['stages'][s],b['stages'][s]
            z.append((x[-1]-y[-1],x[2]-y[2],a['n']-b['n']))
        print(o,m,'end stage',s,len(z),'early',wtl([x for x,t,d in z]),'mean seconds saved',round(st.mean(t for x,t,d in z),4),'later net',sum(d-x for x,t,d in z))
    if g=='public':
        for i in [123,165,264,266,292]:
            print('prior',i,[tuple(rows[g,i,p,m]['n'] for m in modes) for p in (0,1)])
if __name__=='__main__':score(Path(sys.argv[1]),Path(sys.argv[2]))
