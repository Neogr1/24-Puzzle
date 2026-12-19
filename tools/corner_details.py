from score_corner import *
import random
def report(src):
    data={}
    for f in src.rglob('row-*.csv'):
        a=dict(zip(fields,next(csv.reader(f.open()))));i=int(a['case']);data[i,a['mode']]=a
    def at(a,t):
        return min(int(row.split(':')[1]) for row in a['events'].split(';') if row and float(row.split(':')[0])<=t)
    ids=sorted(i for i,m in data if m=='repair')
    diffs=[];by=defaultdict(list);buckets=defaultdict(list)
    for i in ids:
        c,r=[data[i,m] for m in ['control','repair']]
        delta=len(c['path'])-len(r['path'])
        diffs.append(delta)
        by[at(c,30)-at(r,30)].append(delta)
        for v in r['segments'].split(';'):
            if not v or v[0]=='F':continue
            cut,n,gap,u,t=v[1:].split(':')
            buckets[(int(n)//10)*10].append((int(n)-int(u),float(t)))
    rng=random.Random(241219)
    b=sorted(sum(rng.choices(diffs,k=len(ids)))/len(ids) for _ in range(20000))
    print('bootstrap',b[499],b[19499])
    print('initially matched',Counter(by[0]))
    for m in ('control','repair'):
        a=[data[i,m] for i in ids]
        print(m,'pre to post',Counter(at(r,30)-len(r['path']) for r in a),'proved',sum(int(r['lower'])==len(r['path']) for r in a),'mean lower',st.mean(int(r['lower']) for r in a))
    for k,v in sorted(buckets.items()):print(k,len(v),sum(g>0 for g,t in v),sum(g for g,t in v),round(sum(t for g,t in v),1))
    print('new proofs',[(i,len(data[i,'control']['path']),len(data[i,'repair']['path'])) for i in ids if max(int(data[i,m]['lower']) for m in ['control','repair'])==min(len(data[i,m]['path']) for m in ['control','repair'])])
    for i in ids:
        c,r=[data[i,m] for m in ['control','repair']]
        if abs(len(c['path'])-len(r['path']))>=4:print(i,len(c['path']),len(r['original']),len(r['path']),r['segments'][:180])
if __name__=='__main__':report(Path(sys.argv[1]))
