"""Reconstruct each five-second prefix and verify the three 30-second branches."""
from pathlib import Path
import csv,sys,random,statistics as st
from score_join2 import ci,wtl,repo,replay,readlines,check
fields='case mode shard slot cpu prefix spent elapsed seed_lower lower expanded initial seed path trace'.split()
modes=('forward','fixed','rotate')
def run(src,dest):
    ls=random.Random(20261224).sample(readlines('uniform/hard253'),32)
    bs={int(l.split()[0]):list(map(int,l.split()[2:])) for l in ls}
    ids=list(bs)
    prior={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'docs/research/segment-records.csv').open())}
    rows={}
    for f in sorted(src.rglob('long-*.csv')):
        for raw in csv.reader(f.open()):
            if raw==fields:continue
            check(len(raw)==len(fields),f)
            a=dict(zip(fields,raw));i,m=int(a['case']),a['mode'];j=ids.index(i);k=i,m
            slot=int(a['slot'])
            check(k not in rows and j%8==int(a['shard']) and 0<=slot<3 and modes[(slot+j//8+j%8)%3]==m,k)
            check(all(replay(bs[i],a[x]) for x in ('initial','seed','path')),k)
            n=len(a['path']);s=len(a['seed']);l,u=prior[i]
            check(100<=l and max(l,int(a['lower']))<=min(n,u) and n<=s<=len(a['initial']) and (s-n)%2==0,k)
            t=float(a['spent']);end=float(a['elapsed'])
            check(0<float(a['prefix'])<=t<=end<32,k)
            prev=s
            for j,event in enumerate(z for z in a['trace'].split(';') if z):
                z,d,v,w=event.split(':')
                check(m!='forward' and int(z)==(0 if m=='fixed' else j%4) and 0<=int(d)<=8,k)
                check(t<=float(v)<=end and n<=int(w)<=prev and (int(w)-n)%2==0,k)
                t=float(v);prev=int(w)
            if m!='forward':check(n==prev,k)
            a['n']=n;rows[k]=a
    check(len(rows)==96,'count')
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'long-raw.csv').open('w') as fp,(dest/'lengths.csv').open('w') as sf:
        w=csv.DictWriter(fp,fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
        t=csv.writer(sf,lineterminator='\n');t.writerow(['case','initial','seed',*modes])
        for i in ids:
            r=[rows[i,m] for m in modes]
            for x in ('initial','seed','seed_lower','cpu','prefix','spent'):
                check(len({a[x] for a in r})==1,(i,x))
            check(max(int(a['lower']) for a in r)<=min(a['n'] for a in r),i)
            w.writerows(r);t.writerow([i,len(r[0]['initial']),len(r[0]['seed']),*[a['n'] for a in r]])
    print('seed',st.mean(len(rows[i,'fixed']['seed']) for i in ids),'max',max(float(a['spent']) for a in rows.values()))
    for m in modes:
        rr=[rows[i,m] for i in ids]
        print(m,st.mean(a['n'] for a in rr),wtl([len(a['seed'])-a['n'] for a in rr]),'max',max(float(a['elapsed']) for a in rr),'late',sum(float(a['elapsed'])>30 for a in rr))
        for other in modes[:modes.index(m)]:
            d=[rows[i,other]['n']-a['n'] for i,a in zip(ids,rr)]
            print('vs',other,wtl(d),ci(d,8))
    print('distinct results',[(i,len(rows[i,'fixed']['seed']),*[rows[i,m]['n'] for m in modes]) for i in ids if len({rows[i,m]['n'] for m in modes})>1])
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]))
