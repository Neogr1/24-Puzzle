"""Audit common checkpoints and compare final paired results across two cohorts."""
from score_corner import boards,check,fields,repo,replay
import random,statistics as st,csv,sys
from pathlib import Path
from collections import Counter,defaultdict
modes=('forward','previous','long90','near90')
def run(src,base,dest):
    b=boards(base,'uniform4096')
    with open(base/'bounds.csv') as f:labels={int(a['id']):a for a in csv.DictReader(f)}
    rng=random.Random(20261220)
    reg=rng.sample([i for i,a in labels.items() if i<=2048 and int(a['lower'])>=100],32)
    extra=rng.sample([i for i,a in labels.items() if i<=2048 and 96<=int(a['lower'])<100 and a['quick']=='0'],32)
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
                for log in a['segments'].split(';'):
                    if not log:continue
                    tag=log[0];edge=False
                    if tag=='F':
                        v=int(log[2:]);length=n
                    else:
                        check(tag in ('P','S') and m!='forward',k)
                        cut,length,gap,v,t=log[1:].split(':')
                        cut,length,gap,v=map(int,(cut,length,gap,v))
                        edge=min(cut,n-cut)<8
                        check(length==(cut if tag=='P' else n-cut) and 0<cut<n and gap>=2 and length>=(28 if m=='previous' else 90) and float(t)>=0,k)
                        check(not edge or m=='near90',k)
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
    for i in ids:
        rr=[rows[i,m] for m in modes]
        check(len({a['cpu'] for a in rr})==4,i)
        for name in ('original','initial','initial_lower'):check(len({a[name] for a in rr})==1,i)
        pre=[[(t,x) for t,x in a['events_list'] if t<=float(a['initial'])] for a in rr]
        check(all(x==pre[0] and x[-1][1]==len(rr[0]['original']) for x in pre),i)
        check(max([int(a['lower']) for a in rr]+[int(labels[i]['lower'])])<=min([len(a['path']) for a in rr]+[int(labels[i]['upper'])]),i)
    def size(i,m):return len(rows[i,m]['path'])
    def initial(i):return len(rows[i,'forward']['original'])
    dest.mkdir(exist_ok=True,parents=True)
    with open(dest/'long-summary.csv','w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['case','group','initial',*modes,*[m+'_lower' for m in modes]])
        for i in ids:w.writerow([i,'regression' if i in reg else 'additional',initial(i),*[size(i,m) for m in modes],*[rows[i,m]['lower'] for m in modes]])
    with open(dest/'long-raw.csv','w') as f:
        w=csv.DictWriter(f,fieldnames=fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
        for i in ids:
            for m in modes:w.writerow(rows[i,m])
    print('max',max(float(a['elapsed']) for a in rows.values()),'overtime',sum(float(a['elapsed'])>120 for a in rows.values()))
    for tag,group in [('hard',reg),('extra',extra),('all',ids)]:
        print(tag,'initial',st.mean(initial(i) for i in group))
        for m in modes:
            aa=[rows[i,m] for i in group]
            print(m,'avg at 60/90/120',*[round(st.mean(min(v for t,v in a['events_list'] if t<=s) for a in aa),4) for s in (60,90,120)],'improved',sum(size(i,m)<initial(i) for i in group),'bound',st.mean(int(a['lower']) for a in aa),'proof',sum(len(a['path'])==int(a['lower']) for a in aa))
        for old,new in [('forward','previous'),('forward','near90'),('previous','long90'),('previous','near90'),('long90','near90')]:
            diff=[size(i,old)-size(i,new) for i in group]
            print(old,new,'win/tie/loss/net',sum(d>0 for d in diff),diff.count(0),sum(d<0 for d in diff),sum(diff))
    for m in modes:
        sums=defaultdict(list)
        for i in ids:
            for t,edge,n,g in parts[i,m]:sums['edge' if edge else t].append(g)
        print(m,{k:(len(v),sum(x>0 for x in v),sum(v)) for k,v in sums.items()})
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else repo/'benchmarks/uniform',Path(sys.argv[3]) if len(sys.argv)>3 else Path('long-output'))
