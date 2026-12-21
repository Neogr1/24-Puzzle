"""Replay paired five-second searches and check the width-change logs."""
import csv,sys,random,statistics as st
from collections import Counter,defaultdict
from pathlib import Path
from score_corner import repo,replay,check
modes=('orig','warm','live24','live20')
fields='case ref rep shard mode cpu elapsed lower expanded path trace changes'.split()
def readlines(name):
    return [l for l in (repo/'benchmarks'/(name+'.txt')).read_text().splitlines() if l and l[0]!='#']
def sample(name):
    return {int(l.split()[0]) for l in readlines('uniform/'+name)}
def load(src):
    skip=sample('quick496')|sample('reserve496')|sample('live496')
    pool=[l for l in readlines('uniform/uniform4096') if int(l.split()[0])<=2048 and int(l.split()[0]) not in skip]
    check(len(pool)==560 and random.Random(20261230).sample(pool,496)==readlines('uniform/fourth496'),'sample')
    bs={}
    for g,name in [('public','deepcubea496'),('random','uniform/fourth496')]:
        for j,l in enumerate(readlines(name)):
            i,ref,*b=map(int,l.split());bs[g,i]=(j,ref,b)
    bounds={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'benchmarks/uniform/bounds.csv').open())}
    rows={}
    for f in sorted(src.rglob('pace-*.csv')):
        for r in csv.reader(f.open()):
            if r==fields:continue
            check(len(r)==len(fields),f)
            a=dict(zip(fields,r))
            i,m,ref=int(a['case']),a['mode'],int(a['ref'])
            g='random' if ref==-1 else 'public'
            k=g,i,m;check(k not in rows and m in modes and a['rep']=='0',k)
            j,d,b=bs[g,i];n=len(a['path']);lo,hi=(ref,ref) if ref>=0 else bounds[i]
            check(j%16==int(a['shard']) and d==ref and replay(b,a['path']),k)
            check(max(lo,int(a['lower']))<=min(hi,n) and (n-lo)%2==0,k)
            check(0<float(a['elapsed'])<7 and int(a['expanded'])>=0,k)
            if m=='warm':
                check(not a['changes'] and not a['trace'],k)
                a['updates']=[];a['stages']=[];a['n']=n;rows[k]=a
                continue
            passes=[];start=0;prev=0;total=0
            for s,entry in enumerate(a['trace'].rstrip(';').split(';')):
                stage,width,t,u,e,l,v=entry.split(':')
                w,t,u,e,l,v=int(width),float(t),float(u),int(e),int(l),int(v)
                check(s==int(stage) and start<=t<=u<=float(a['elapsed'])+.00001,k)
                check(w==([512,2048,8192,32768][s] if s<4 else 65536),k)
                check((not prev or n<=v<=prev) and (not v or (v-n)%2==0),k)
                prev=v;start=u;total+=e
                passes.append((w,t,u,e,l,v))
            check(prev==n and total==int(a['expanded']) and float(a['elapsed'])<7,k)
            changes=[];last=0;cap=32768
            for change in a['changes'].split(';'):
                if not change:continue
                depth,w=map(int,change.split(':'))
                check(m in ('live24','live20') and len(passes)>3 and 28<=depth<=passes[3][4] and depth>last and depth%8==4,k)
                check(4096<=w<cap and w%1024==0,k)
                last=depth;cap=w;changes.append((depth,w))
            a['updates']=changes;a['stages']=passes;a['n']=n;rows[k]=a
    check(len(bs)==992 and len(rows)==3968,len(rows))
    for g,i in bs:
        rr=[rows[g,i,m] for m in modes]
        check(len({a['cpu'] for a in rr})==4 and max(int(a['lower']) for a in rr)<=min(a['n'] for a in rr),(g,i))
    return rows,bs
def wtl(d):return sum(x>0 for x in d),d.count(0),sum(x<0 for x in d),sum(d)
def run(src,dest):
    rows,bs=load(src)
    dest.mkdir(exist_ok=True,parents=True)
    rng=random.Random(20261221)
    for g in ('public','random'):
        ids=[i for group,i in bs if group==g]
        print(g)
        with (dest/f'live-{g}-summary.csv').open('w') as f:
            w=csv.writer(f,lineterminator='\n');w.writerow(['case','ref',*modes,'warm_lower','live24_changes','live20_changes'])
            for i in ids:
                r=[rows[g,i,m] for m in modes]
                w.writerow([i,r[0]['ref'],*[a['n'] for a in r],r[1]['lower'],r[2]['changes'],r[3]['changes']])
        for m in modes:
            rr=[rows[g,i,m] for i in ids]
            with (dest/f'pace-{g}-{m}.csv').open('w') as f:
                w=csv.DictWriter(f,fields,extrasaction='ignore',lineterminator='\n');w.writeheader();w.writerows(rr)
            t=[float(a['elapsed']) for a in rr]
            p=[a['stages'][3] for a in rr if len(a['stages'])>3]
            print(m,'length',round(st.mean(a['n'] for a in rr),5),'mean/max/late',round(st.mean(t),4),max(t),sum(x>5 for x in t),'at deadline',sum(z[2]>=4.7 for z in p),'updates',sum(bool(a['updates']) for a in rr),'reduced upfront',sum(z[0]<32768 for z in p))
            if g=='public':print('error%',round(st.mean(a['n']/int(a['ref'])-1 for a in rr)*100,5),Counter(a['n']-int(a['ref']) for a in rr))
            for old in modes[:modes.index(m)]:
                d=[rows[g,i,old]['n']-rows[g,i,m]['n'] for i in ids]
                sam=sorted(sum(rng.choices(d,k=len(d)))/len(d) for _ in range(10000))
                print('vs',old,wtl(d),'95%',round(sam[249],5),round(sam[9749],5),'min max',min(d),max(d))
            if m.startswith('live'):
                sub=defaultdict(list)
                for i,a in zip(ids,rr):
                    b=rows[g,i,'orig']
                    deadline=len(b['stages'])>3 and b['stages'][3][2]>=4.7
                    sub[bool(a['updates']),deadline].append(b['n']-a['n'])
                print('changed, orig deadline',{k:wtl(v) for k,v in sub.items()})
                print('first changes',Counter(a['updates'][0][0] for a in rr if a['updates']))
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]))
