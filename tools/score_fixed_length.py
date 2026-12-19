"""Audit common checkpoints and compare final paired results across two cohorts."""
from score_corner import boards,check,fields,repo,replay
import random,statistics as st,csv,sys
from pathlib import Path
from collections import Counter,defaultdict
modes=('cap30','budget','order','both')
def run(src,base,dest):
    b=boards(base,'uniform4096')
    with open(base/'bounds.csv') as f:labels={int(a['id']):a for a in csv.DictReader(f)}
    rng=random.Random(20261220)
    old=rng.sample([i for i,a in labels.items() if i<=2048 and int(a['lower'])>=100],32)
    pool=[i for i,a in labels.items() if i<=2048 and 96<=int(a['lower'])<100 and a['quick']=='0']
    prev=rng.sample(pool,32)
    prev+=random.Random(20261221).sample([i for i in pool if i not in prev],32)
    rng=random.Random(20261222)
    reg=rng.sample([i for i,a in labels.items() if i<=2048 and i not in old and int(a['lower'])>=100],32)
    extra=rng.sample([i for i in pool if i not in prev],32)
    attempts=defaultdict(list)
    ids=reg+extra;rows={};parts=defaultdict(list)
    for f in ([src] if src.is_file() else src.rglob('row-*.csv')):
        with f.open() as fp:
            for raw in csv.reader(fp):
                if raw==fields:continue
                check(len(raw)==len(fields),f)
                a=dict(zip(fields,raw));i=int(a['case']);m=a['mode'];k=i,m
                check(i in ids and k not in rows and m in modes,k)
                for x in ('original','path'):check(replay(b[i],a[x]),k)
                n=len(a['original']);u=len(a['path'])
                check(int(a['initial_lower'])<=int(a['lower'])<=u<=n,k)
                check(0<float(a['initial'])<=float(a['elapsed'])<122,k)
                small_seen=False
                for log in a['segments'].split(';'):
                    if not log:continue
                    tag=log[0];edge=False
                    if tag=='F':
                        v=int(log[2:]);length=n
                    else:
                        check(tag in ('P','S'),k)
                        cut,length,gap,v,t,first,start=log[1:].split(':')
                        cut,length,gap,v=map(int,(cut,length,gap,v))
                        edge=min(cut,n-cut)<8
                        check(length==(cut if tag=='P' else n-cut) and 0<cut<n and gap>=2 and length>=90 and float(t)>=0,k)
                        check(not edge,k)
                        t,first,start=map(float,(t,first,start))
                        check(float(a['initial'])-.001<=start<=start+t<=float(a['elapsed'])+.001,k)
                        check(first==-1 or (0<=first<=t+.001 and v<length),k)
                        small=n-length<16
                        if m in ('order','both'):check(small or not small_seen,k)
                        small_seen=(small or small_seen) and v==length
                        cap=10 if m in ('budget','both') and small else 30
                        check(t<=cap+1,k)
                        attempts[m].append((i,tag,cut,length,gap,t,first,start,length-v))
                    check(0<v<=length and (length-v)%2==0,k)
                    parts[k].append((tag,edge,length,length-v))
                    n-=length-v
                check(n==u,k)
                ev=[(float(t),int(v)) for t,v in (s.split(':') for s in a['events'].split(';') if s)]
                check(ev and ev[-1][1]==u and all(0<=t<=float(a['elapsed'])+.05 and v>=u and (v-u)%2==0 for t,v in ev),k)
                check(all(x<=y and p>q for (x,p),(y,q) in zip(ev,ev[1:])),k)
                a['events_list']=ev
                rows[k]=a
    check(len(rows)==256,'missing cases')
    for att in attempts.values():att.sort(key=lambda x:(x[0],x[7]))
    for i in ids:
        rr=[rows[i,m] for m in modes]
        check(len({a['cpu'] for a in rr})==4,i)
        for name in ('original','initial','initial_lower'):check(len({a[name] for a in rr})==1,i)
        pre=[[(t,x) for t,x in a['events_list'] if t<=float(a['initial'])] for a in rr]
        check(all(x==pre[0] and x[-1][1]==len(rr[0]['original']) for x in pre),i)
        check(max([int(a['lower']) for a in rr]+[int(labels[i]['lower'])])<=min([len(a['path']) for a in rr]+[int(labels[i]['upper'])]),i)
    def size(i,m):return len(rows[i,m]['path'])
    def initial(i):return len(rows[i,'cap30']['original'])
    dest.mkdir(exist_ok=True,parents=True)
    with open(dest/'fixed-summary.csv','w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['case','group','initial',*modes,*[m+'_lower' for m in modes]])
        for i in ids:w.writerow([i,'hard' if i in reg else 'fresh',initial(i),*[size(i,m) for m in modes],*[rows[i,m]['lower'] for m in modes]])
    with open(dest/'fixed-raw.csv','w') as f:
        w=csv.DictWriter(f,fieldnames=fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
        for i in ids:
            for m in modes:w.writerow(rows[i,m])
    print('max',max(float(a['elapsed']) for a in rows.values()),'overtime',sum(float(a['elapsed'])>120 for a in rows.values()))
    for tag,group in [('hard',reg),('extra',extra),('all',ids)]:
        print(tag,'initial',st.mean(initial(i) for i in group))
        for m in modes:
            aa=[rows[i,m] for i in group]
            print(m,'avg at 60/90/120',*[round(st.mean(min(v for t,v in a['events_list'] if t<=s) for a in aa),4) for s in (60,90,120)],'improved',sum(size(i,m)<initial(i) for i in group),'bound',st.mean(int(a['lower']) for a in aa),'proof',sum(len(a['path'])==int(a['lower']) for a in aa))
        for old,new in [('cap30',m) for m in modes[1:]]:
            diff=[size(i,old)-size(i,new) for i in group]
            print(old,new,'win/tie/loss/net',sum(d>0 for d in diff),diff.count(0),sum(d<0 for d in diff),sum(diff))
    for m in modes:
        sums=defaultdict(list)
        for i in ids:
            for t,edge,n,g in parts[i,m]:sums['edge' if edge else t].append(g)
        print(m,{k:(len(v),sum(x>0 for x in v),sum(v)) for k,v in sums.items()})
        att=attempts[m]
        print('active boards',len(set(x[0] for x in att)),'seconds',round(sum(x[5] for x in att),2),'first within 10 / 10-15 / >15 / unknown',*[sum(lo<x[6]<=hi for x in att) for lo,hi in [(-.5,10),(10,15),(15,122)]],sum(x[-1]>0 and x[6]<0 for x in att))
        print('late',[(x[0],round(x[6],2),x[-1]) for x in att if x[6]>10])
    with open(dest/'attempts.csv','w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow('mode case direction cut length slack seconds first start saved'.split())
        for m in modes:
            for x in attempts[m]: w.writerow([m,*x])
    # Count only attempts through the first successful repair on each board.
    # Once the path changes, the original endpoints are no longer comparable.
    for label,group in [('hard',reg),('fresh',extra),('all',ids)]:
        for m in modes:
            seen=set()
            by=defaultdict(list)
            for i,tag,cut,n,g,t,first,start,saved in attempts[m]:
                if i not in group or i in seen:continue
                if saved:seen.add(i)
                by['8-15' if initial(i)-n<16 else '16+'].append((t,saved))
            if label=='all' or m=='cap30':
                for key,z in sorted(by.items()):
                    sec=sum(x for x,_ in z);moves=sum(y for _,y in z)
                    print(label,m,key,len(z),sum(y>0 for _,y in z),moves,round(sec,2),round(100*moves/sec,3))
    rng=random.Random(20261219)
    for m in modes[1:]:
        deltas=[[size(i,'cap30')-size(i,m) for i in g] for g in (reg,extra)]
        samples=sorted(sum(sum(rng.choices(d,k=len(d))) for d in deltas)/len(ids) for _ in range(20000))
        print('saved per board vs cap30',m,'bootstrap 95%',samples[499],samples[19499])
    # Integrate improvements over [30,120] using discovery timestamps.
    def area(i,m):
        ev=rows[i,m]['events_list']
        return sum((before-after)*max(0,120-max(30,t)) for (_,before),(t,after) in zip(ev,ev[1:]) if before<=initial(i))/90
    starts={}
    for m in modes:
        for i,tag,cut,n,g,t,first,start,saved in attempts[m]:
            starts.setdefault((i,m),(tag,cut,n,g))
        print(m,'mean saved 30-120',round(st.mean(area(i,m) for i in ids),5))
    for i in ids:
        for a,b in [('cap30','budget'),('order','both')]:
            check(starts.get((i,a))==starts.get((i,b)),(i,a,b))
    print('reranked first',sum(starts.get((i,'cap30'))!=starts.get((i,'order')) for i in ids))
    for m in modes[1:]:
        for sec in (60,90,120):
            def at(i,p):return min(v for t,v in rows[i,p]['events_list'] if t<=sec)
            d=[at(i,'cap30')-at(i,m) for i in ids]
            print(sec,m,'win/tie/loss/net',sum(x>0 for x in d),d.count(0),sum(x<0 for x in d),sum(d))
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else repo/'benchmarks/uniform',Path(sys.argv[3]) if len(sys.argv)>3 else Path('fixed-output'))
