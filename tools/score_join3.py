"""Verify each goal-correction trial against its seed, move budget, and corner path."""
from pathlib import Path
import sys,csv,statistics as st
from score_join import sets
from score_tail import check,replay,repo,wtl,ci
from score_tail3 import audit as load_full
modes=('plain','half','full','mix')
fields='case group shard mode cpu shift expanded elapsed path trace'.split()
def anchor(b,seed):
    def d(z):
        y,x=divmod(z,5)
        return min(x,4-x)+min(y,4-y)
    z=b.index(24);s=''
    while d(z):
        options={}
        y,x=divmod(z,5)
        for m,k,valid in [('L',-1,x>0),('R',1,x<4),('U',-5,y>0),('D',5,y<4)]:
            if valid and d(z+k)+len(s)+1<=4:options[m]=z+k
        m=seed[len(s)] if seed[len(s)] in options else min(options,key=lambda m:d(options[m]))
        z=options[m];s+=m
    return s
def run(src,dest,base):
    baseline,bs=load_full(base,sets(),'join');rows={}
    for f in sorted(src.rglob('goal-*.csv')):
        for raw in csv.reader(f.open()):
            if raw==fields:continue
            check(len(raw)==len(fields),f);a=dict(zip(fields,raw))
            g,i,m=int(a['group']),int(a['case']),a['mode'];k=g,i,m
            j,ref,b=bs[g,i];seed=baseline[g,i,'join']['seed']
            check(k not in rows and m in modes and int(a['shard'])==j%16,k)
            check(a['shift']==anchor(b,seed) and replay(b,a['path']),k)
            prev=len(seed);n=len(a['path']);exp=0
            check(ref<=n<=prev and n>=int(baseline[g,i,'warm']['lower']) and (prev-n)%2==0,k)
            steps=[entry for entry in a['trace'].split(';') if entry]
            check(len(steps)<=6 and 0<float(a['elapsed'])<61,k)
            for o,x in enumerate(steps):
                w,e,l=map(int,x.split(':'))
                check(w==(2*(o%2) if m=='mix' else modes.index(m)) and exp<=e<=1500000 and n<=l<=prev and (l-n)%2==0,k)
                exp=e;prev=l
            check(exp==int(a['expanded']) and prev==n,k)
            a['n']=n;rows[k]=a
    check(len(rows)==2496,len(rows))
    dest.mkdir(parents=True,exist_ok=True)
    for g,name in enumerate(('public','random')):
        ids=[i for x,i in bs if x==g]
        with (dest/f'goal-{name}.csv').open('w') as fp,(dest/f'lengths-{name}.csv').open('w') as sf:
            w=csv.DictWriter(fp,fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
            t=csv.writer(sf,lineterminator='\n');t.writerow(['case','ref','shift','seed',*modes])
            for i in ids:
                r=[rows[g,i,m] for m in modes]
                check(len({a['cpu'] for a in r})==4 and len({a['shift'] for a in r})==1,i)
                if not r[0]['shift']:
                    check(all(a['path']==r[0]['path'] and a['expanded']==r[0]['expanded'] for a in r[2:]),i)
                w.writerows(r)
                t.writerow([i,bs[g,i][1],r[0]['shift'],len(baseline[g,i,'join']['seed']),*[a['n'] for a in r]])
        print(name)
        for m in modes:
            r=[rows[g,i,m] for i in ids]
            d=[rows[g,i,'plain']['n']-a['n'] for i,a in zip(ids,r)]
            gains=[len(baseline[g,i,'join']['seed'])-a['n'] for i,a in zip(ids,r)]
            print(m,'mean',st.mean(a['n'] for a in r),'improve',wtl(gains),'vs plain',wtl(d),ci(d),'reached limit',sum(int(a['expanded'])==1500000 for a in r),'mean expanded',round(st.mean(int(a['expanded']) for a in r)),'time',round(st.mean(float(a['elapsed']) for a in r),4))
            if not g:print('exact',sum(a['n']==bs[g,i][1] for i,a in zip(ids,r)),'error%',st.mean(100*(a['n']/bs[g,i][1]-1) for i,a in zip(ids,r)))
            print('by offset',[(z,wtl([v for v,a in zip(d,r) if len(a['shift'])==z])) for z in range(5)])
            print('cap-matched',wtl([v for v,i in zip(d,ids) if all(int(rows[g,i,p]['expanded'])==1500000 for p in modes)]))
            print('examples',[(i,len(baseline[g,i,'join']['seed']),rows[g,i,'plain']['n'],a['n']) for i,a in zip(ids,r) if abs(rows[g,i,'plain']['n']-a['n'])>=4][:6])
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]),Path(sys.argv[3]) if len(sys.argv)>3 else Path('joinout'))
