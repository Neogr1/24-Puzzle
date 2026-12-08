import csv,zipfile,statistics,time,sys
from constructive_pilot import solve,replay,ORDERS,ADJ,tail,plan
z=zipfile.ZipFile(sys.argv[1]); t=time.perf_counter();tail()
for o in ORDERS:plan(o)
print('cohort,n,root_mean,root_max,root_extra_mean,root_over205,original_mean,refined_mean,improved,max_gain,mean_refine_ms,checkpoints')
for suite in ('korf50','own_uniform100'):
    rows=[r for p in z.namelist() if p.startswith(suite+'_30s/') and p.endswith('.csv') and '/champion_' in p for r in csv.DictReader(z.read(p).decode().splitlines())]
    expected=50 if suite=='korf50' else 100;assert len(rows)==expected and len({r['case'] for r in rows})==expected
    roots=[];old=[];new=[];gains=[];elapsed=0;nc=0
    for r in rows:
        b=tuple(map(int,r['board'].split()));q=list(b);blank=q.index(24);orig=[]
        for m in r['path']:
            p=blank+{'U':-5,'D':5,'L':-1,'R':1}[m];assert p in ADJ[blank];q[blank],q[p]=q[p],q[blank];blank=p;orig.append(p)
        replay(b,orig);assert len(orig)==int(r['length'])
        root=min((solve(b,o,g) for o in ORDERS for g in (False,True)),key=len);replay(b,root);roots.append(len(root))
        t0=time.perf_counter();best=orig;q=list(b);blank=q.index(24)
        for i,p in enumerate(orig,1):
            q[blank],q[p]=q[p],q[blank];blank=p
            if i%8 or i>=len(best):continue
            md=sum(abs(j//5-x//5)+abs(j%5-x%5) for j,x in enumerate(q) if x!=24)
            if i+md>=len(best):continue
            nc+=1
            for o in ORDERS:
                for g in (False,True):
                    suffix=solve(q,o,g)
                    if i+len(suffix)<len(best):best=orig[:i]+suffix;replay(b,best)
        elapsed+=time.perf_counter()-t0
        replay(b,best);assert len(best)>=int(r['lower']);ref=int(r['known_optimal']);assert ref<0 or len(best)>=ref
        old.append(len(orig));new.append(len(best));gains.append(len(orig)-len(best))
    print(','.join(map(str,[suite,len(rows),statistics.mean(roots),max(roots),statistics.mean(l-int(r['known_optimal']) for l,r in zip(roots,rows)) if suite=='korf50' else '',sum(x>205 for x in roots),statistics.mean(old),statistics.mean(new),sum(g>0 for g in gains),max(gains),elapsed*1000/len(rows),nc])))
