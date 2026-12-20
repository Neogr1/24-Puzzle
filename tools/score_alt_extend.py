"""Replay original, alternate, repaired and returned paths; compare paired outcomes."""
from score_corner import check,boards,replay,repo,fields
from pathlib import Path
import csv,random,sys,statistics as st
from collections import Counter
modes=('cap30','first30','first10','extend')
def run(src,base,docs,dest):
    b=boards(base,'uniform4096')
    old={int(a['case']) for n in ('archive','alt') for a in csv.DictReader((docs/(n+'-summary.csv')).open())}
    pool=[i for i in boards(base,'hard253') if i not in old]
    check(len(pool)==125,'pool')
    ids=random.Random(20261226).sample(pool,64)
    bounds={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((docs/'segment-records.csv').open())}
    rows={};stats={m:Counter() for m in modes}
    if src.is_file():
        archive={int(a['case']):a['archive'].split() for a in csv.DictReader(src.open())}
    else:
        archive={i:next(src.rglob(f'archive-{i}.txt')).read_text().splitlines() for i in ids}
    for i in ids:
        check(all(replay(b[i],p) for p in archive[i]),i)
    for f in ([src] if src.is_file() else src.rglob('row-*.csv')):
        for raw in csv.reader(f.open()):
            if raw[0]=='case':continue
            check(len(raw)==len(fields)+int(src.is_file()),f)
            a=dict(zip(fields,raw));i=int(a['case']);m=a['mode'];k=i,m
            check(i in ids and k not in rows and m in modes,k)
            if src.is_file():check(raw[-1].split()==archive[i],k)
            a['archive']=' '.join(archive[i])
            path=a['original'];final=a['path'];lo,hi=bounds[i]
            check(replay(b[i],path) and replay(b[i],final),k)
            check(int(a['initial_lower'])<=int(a['lower']) and max(lo,int(a['lower']))<=min(hi,len(final))<=len(path),k)
            start=float(a['initial']);end=float(a['elapsed'])
            check(0<start<=end<122,k)
            used=False;stats_m=stats[m];seen=set()
            for log in a['segments'].strip(';').split(';'):
                if not log:continue
                if log.startswith('F:'):
                    check(int(log[2:])==len(final)<=len(path),k)
                    stats_m['forward_saved']+=len(path)-len(final)
                    path=final;continue
                tag=log[0]
                cut,n,g,v,t,first,stamp,alt,p,part=log[1:].split(':')
                cut,n,g,v,alt=map(int,(cut,n,g,v,alt))
                t,first,stamp=map(float,(t,first,stamp))
                check(tag in 'PS' and min(cut,len(p)-cut)>=8 and n==(cut if tag=='P' else len(p)-cut) and n>=90,k)
                check(len(part)==v<=n and 0<=len(p)-len(path)<=min(g-2,6),k)
                check(start-.001<=stamp<=stamp+t<=end+.001 and t<(11 if alt and m=="first10" else 31),k)
                check((first==-1 and v==n) or (0<=first<=t+.001 and v<n),k)
                start=stamp+t
                check((alt==0 and p==path) or (alt==1 and p in archive[i] and p!=path and m!='cap30'),k)
                z=b[i].index(24)+sum(dict(U=-5,D=5,L=-1,R=1)[d] for d in p[:cut])
                check(z in (0,4,20,24),k)
                q=part+p[cut:] if tag=='P' else p[:cut]+part
                check(replay(b[i],q),k)
                gain=max(0,len(path)-len(q))
                if alt:
                    used=True
                    stats_m.update(attempts=1,local=int(v<n),wins=int(gain>0),saved=gain)
                    stats_m['seconds']+=t
                    fixed=p[cut:] if tag=='P' else p[:cut]
                    if not (path.endswith(fixed) if tag=='P' else path.startswith(fixed)):
                        stats_m.update(distinct=1,distinct_saved=gain)
                else:stats_m['main_saved']+=gain
                if gain:path=q
            check(path==final,k)
            stats_m['boards']+=int(used)
            ev=[(float(t),int(v)) for t,v in (s.split(':') for s in a['events'].split(';') if s)]
            check(ev and ev[-1][1]==len(final) and all(0<=t<=end+.01 and v>=len(final) and (v-len(final))%2==0 for t,v in ev),k)
            check(all(t<=u and x>y for (t,x),(u,y) in zip(ev,ev[1:])),k)
            a['ev']=ev;rows[k]=a
    check(len(rows)==256,'rows')
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'extend-raw.csv').open('w') as f,(dest/'extend-summary.csv').open('w') as sf:
        w=csv.DictWriter(f,fieldnames=fields+['archive'],extrasaction='ignore',lineterminator='\n');w.writeheader()
        sw=csv.writer(sf,lineterminator='\n');sw.writerow(['case','group','initial','alternates','within6',*modes])
        for i in ids:
            r=[rows[i,m] for m in modes]
            check(len({a['cpu'] for a in r})==4,i)
            for name in ['original','initial','initial_lower']:check(len({a[name] for a in r})==1,i)
            pre=[[(t,v) for t,v in a['ev'] if t<=float(a['initial'])] for a in r]
            n=len(r[0]['original'])
            check(all(x==pre[0] and x[-1][1]==n for x in pre),i)
            check(max(int(a['lower']) for a in r)<=min(len(a['path']) for a in r),i)
            sw.writerow([i,'validation',n,len(archive[i]),sum(len(p)<=n+6 for p in archive[i]),*[len(a['path']) for a in r]])
            w.writerows(r)
    print('max',max(float(a['elapsed']) for a in rows.values()),'initial',st.mean(len(rows[i,'cap30']['original']) for i in ids))
    for m in modes:
        r=[rows[i,m] for i in ids]
        stats[m]['seconds']=round(stats[m]['seconds'],4)
        print(m,dict(sorted(stats[m].items())), 'improved',sum(len(a['path'])<len(a['original']) for a in r))
        for sec in (60,90,120):
            def at(i,p):return min(v for t,v in rows[i,p]['ev'] if t<=sec)
            delta=[at(i,'cap30')-at(i,m) for i in ids]
            print(sec,st.mean(at(i,m) for i in ids),sum(x>0 for x in delta),delta.count(0),sum(x<0 for x in delta),sum(delta))
    rng=random.Random(20261224)
    for m in modes[1:]:
        diff=[len(rows[i,'cap30']['path'])-len(rows[i,m]['path']) for i in ids]
        samples=sorted(sum(rng.choices(diff,k=len(ids)))/len(ids) for _ in range(20000))
        print(m,'bootstrap',samples[499],samples[19499])
        durations=[]
        for i in ids:
            a=rows[i,m];n=len(a['original'])
            for log in a['segments'].split(';'):
                if not log or log.startswith('F'):continue
                cut,length,g,v,t,first,stamp,alt,p,part=log[1:].split(':')
                u=len(p)-int(length)+int(v)
                if int(alt) and u<n:
                    when=next(time for time,val in a['ev'] if val<n)
                    check(float(stamp)-.001<=when<=float(stamp)+float(t)+.001,i)
                    durations.append((i,round(when-float(stamp),3)))
                n=min(n,u)
        print('first global gain within alternate repair',durations)
    for i in ids:
        def first_key(m):
            seg=rows[i,m]['segments'].split(';')[0]
            if not seg or seg.startswith('F'):return None
            x=seg.split(':')
            return x[0],x[1],x[2],x[7],x[8]
        check(len({first_key(m) for m in modes[1:]})==1,i)
    for label,group in [('all',ids)]:
        for old,new in [('cap30','first30'),('cap30','first10'),('cap30','extend'),('first30','first10'),('first10','extend'),('first30','extend')]:
            d=[len(rows[i,old]['path'])-len(rows[i,new]['path']) for i in group]
            print(label,old,new,'W/T/L/net',sum(x>0 for x in d),d.count(0),sum(x<0 for x in d),sum(d))
            if label=='all':
                samples=sorted(sum(rng.choices(d,k=len(d)))/len(d) for _ in range(20000))
                print('95%',samples[499],samples[19499])
    for m in modes:
        hits=Counter()
        for i in ids:
            a=rows[i,m];n=len(a['original'])
            for idx,seg in enumerate(a['segments'].split(';')):
                if not seg or seg.startswith('F'):continue
                cut,length,g,v,t,first,stamp,alt,p,part=seg[1:].split(':')
                u=len(p)-int(length)+int(v)
                if int(alt):
                    where=['first','second','later'][min(idx,2)]
                    hits[where]+=1
                    hits[where+'_saved']+=max(0,n-u)
                n=min(n,u)
        print(m,'slots',hits,'mean lower',st.mean(int(rows[i,m]['lower']) for i in ids))
    for m in ('first30','first10','extend'):
        counts=Counter();late=[];no_progress=[]
        for i in ids:
            a=rows[i,m];n=len(a['original'])
            for seg in a['segments'].split(';'):
                if not seg or seg.startswith('F'):continue
                cut,length,g,v,t,first,stamp,alt,p,part=seg[1:].split(':')
                u=len(p)-int(length)+int(v)
                if int(alt):
                    t=float(t);first=float(first)
                    key='early' if 0<=first<=10 else 'stalled'
                    counts[key]+=1
                    if t>11:counts[key+'_beyond11']+=1
                    if first<0:no_progress.append(t)
                    if u<n:
                        when=next(time for time,val in a['ev'] if val<n)-float(stamp)
                        if when>10:late.append((i,first,when))
                    if first>10:counts['local_after10']+=1
                n=min(n,u)
        print(m,counts,'late',late,'max stalled seconds',max(no_progress,default=0))
if __name__=='__main__':run(Path(sys.argv[1]),repo/'benchmarks/uniform',repo/'docs/research',Path('extend-output'))
