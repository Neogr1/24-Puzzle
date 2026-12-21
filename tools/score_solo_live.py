"""Validate the order-balanced, sequential Warm2/Live20 replication."""
import csv,random,sys,statistics as st
from pathlib import Path
from score_warm_live import load,fields,wtl,check,replay
from relative_gap import relative
from audit_warm_live import interval,md
def run(src,dest,prior):
    before,boards=load(prior)
    rng=random.Random(20270101)
    names=('warm','live20')
    groups=('public','random')
    sample={g:rng.sample([i for group,i in boards if group==g],128) for g in groups}
    rows={}
    for f in ([src] if src.is_file() else sorted(src.rglob('pace-*.csv'))):
        for raw in csv.reader(f.open()):
            if raw==fields:continue
            check(len(raw)==len(fields),f)
            a=dict(zip(fields,raw))
            i,m=int(a['case']),a['mode'];g=groups[int(a['rep'])]
            k=g,i,m
            check(k not in rows and m in names and sample[g].index(i)%16==int(a['shard']),k)
            j,d,b=boards[g,i];n=len(a['path'])
            check(d==int(a['ref']) and replay(b,a['path']) and 0<float(a['elapsed'])<7,k)
            check(n>=int(a['lower']) and (d<0 or int(a['lower'])<=d<=n),k)
            if m=='live20':
                t=[x.split(':') for x in a['trace'].strip(';').split(';')]
                check(int(t[-1][-1])==n and sum(int(x[4]) for x in t)==int(a['expanded']),k)
                check(float(t[-1][3])<=float(a['elapsed'])+.00001,k)
            else:check(not a['trace'] and not a['changes'],k)
            rows[k]=a
    check(len(rows)==512,'incomplete')
    dest.mkdir(parents=True,exist_ok=True)
    with (dest/'solo-raw.csv').open('w') as f,(dest/'solo-summary.csv').open('w') as sf:
        w=csv.DictWriter(f,fields,lineterminator='\n');w.writeheader()
        s=csv.writer(sf,lineterminator='\n')
        s.writerow(['group','case','first','ref','paired_warm','paired_live20','solo_warm','solo_live20','lower','upper'])
        for g,ids in sample.items():
            bounds={int(a['case']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((prior/f'gap-{g}.csv').open())}
            simple=[];simple_prior=[]
            diffs=[];paired=[];rel=[];order=[];matches=[]
            for j,i in enumerate(ids):
                r=[rows[g,i,m] for m in names]
                check(r[0]['cpu']==r[1]['cpu'],(g,i))
                first=names[(j//16+j%16+groups.index(g))%2];order.append(first)
                old=[before[g,i,m]['n'] for m in names]
                now=[len(a['path']) for a in r]
                l,u=bounds[i]
                l=max(l,*(int(a['lower']) for a in r));u=min(u,*now)
                l+=(u-l)%2
                check(0<l<=u and all((n-u)%2==0 for n in now),(g,i))
                h=md(boards[g,i][2])
                simple.append(relative(now[0]-now[1],h,min(now)))
                simple_prior.append(relative(old[0]-old[1],h,min(old)))
                w.writerows(r);s.writerow([g,i,first,r[0]['ref'],*old,*now,l,u])
                paired.append(old[0]-old[1]);diffs.append(now[0]-now[1])
                rel.append(relative(diffs[-1],l,u))
                matches.append(int(now[1]==u)-int(now[0]==u) if g=='public' else 0)
            def ci(x):return interval([st.mean(x[k::16]) for k in range(16)])
            print(g,'old vs new WTL',wtl(paired),wtl(diffs),'cluster CI',ci(diffs),'change',ci([a-b for a,b in zip(diffs,paired)]))
            print('error difference',*[st.mean(z) for z in zip(*rel)])
            for label,vals in [('paired',simple_prior),('sequential',simple)]:
                print(label,'MD only',*[st.mean(z) for z in zip(*vals)])
            if g=='public':print('exact change',wtl(matches),ci(matches))
            for m in names:
                print('first',m,wtl([d for d,x in zip(diffs,order) if x==m]))
                for label,rr in [('concurrent',before),('sequential',rows)]:
                    r=[rr[g,i,m] for i in ids]
                    t=[float(a['elapsed']) for a in r]
                    print(label,m,'avg',st.mean(len(a['path']) for a in r),'exact',sum(len(a['path'])==int(a['ref']) for a in r),'time mean/max',st.mean(t),max(t),'late',sum(v>5 for v in t),'expanded',round(st.mean(int(a['expanded']) for a in r)))
                    if g=='public':print('error%',st.mean(100*(len(a['path'])/int(a['ref'])-1) for a in r))
            for a,b in [(0,60),(60,70),(70,80),(80,200)]:
                print('md',a,b,wtl([d for d,i in zip(diffs,ids) if a<=md(boards[g,i][2])<b]))
if __name__=='__main__':run(*map(Path,sys.argv[1:]))
