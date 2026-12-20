"""Validate the 1-second routing data and fit a small rule only on quick496."""
from score_corner import check,replay,repo
from pathlib import Path
import csv,sys,statistics as st,random
from collections import Counter
fields='case budget mode cpu seconds reference found length lower expanded rss_kib passes improvements beam reverse_end path time gap cut slack gain last chosen'.split()
dev=['orig','forward','reverse','split']
test=['orig','beam','single','pair']
def feature(a):
    gap,cut,slack,gain,last=map(int,(a[x] for x in ('gap','cut','slack','gain','last')))
    return [len(a['beam']),gap,cut,slack,gain,last,slack-gap,len(a['beam'])-cut]
def load(src,base,public):
    modes=test if public else dev
    b={};rows={}
    for line in (base/('deepcubea496.txt' if public else 'uniform/quick496.txt')).read_text().splitlines():
        if not line.strip() or line[0]=='#':continue
        i,d,*board=map(int,line.split());b[i]=d,board
    check(len(b)==496,'corpus')
    for f in ([src] if src.is_file() else src.rglob('5_*.csv')):
        for r in csv.reader(f.open()):
            if r==fields:continue
            check(len(r)==len(fields),f)
            a=dict(zip(fields,r));i=int(a['case']);m=a['mode'];k=i,m
            check(k not in rows and m in modes and a['budget']=='5',k)
            ref,board=b[i];n=int(a['length'])
            check(int(a['reference'])==ref and (not public or (int(a['lower'])<=ref<=n and (n-ref)%2==0)),k)
            check(a['found']=='1' and n==len(a['path']) and replay(board,a['path']),k)
            check(replay(board,a['beam']) and len(a['beam'])>=n>=int(a['lower']),k)
            check(0<float(a['time'])<=float(a['seconds'])<7,k)
            if not public:check(int(a['chosen'])==dev.index(m),k)
            rows[k]=a
    check(len(rows)==1984,'incomplete')
    for i in b:
        check(len({rows[i,m]['cpu'] for m in modes})==4,i)
        check(max(int(rows[i,m]['lower']) for m in modes)<=min(len(rows[i,m]['path']) for m in modes),i)
    return b,rows
names=['n','gap','cut','slack','gain','last','slack-gap','n-cut']
ranges=[[88,96,104,112],[12,16,20,24],[0,8,16,24],[8,12,16,20],[0,2,4],[0,2],[-8,-4,0],[76,84,92,100]]
def fit(rows,ids):
    # Pick a single action under one condition or a conjunction. Require support.
    ids=[i for i in ids if len({rows[i,m]['beam'] for m in dev})==1]
    feat=[feature(rows[i,'orig']) for i in ids]
    gates=[]
    for j,cuts in enumerate(ranges):
        for t in cuts:
            for le in [True,False]:
                selected={q for q,f in enumerate(feat) if (f[j]<=t)==le}
                gates.append((names[j]+('<=' if le else '>')+str(t),selected))
    best=[]
    for action in [1,2,3]:
        d=[len(rows[i,'orig']['path'])-len(rows[i,dev[action]]['path']) for i in ids]
        valid={q for q,x in enumerate(feat) if action==1 or x[2]>=0}
        for j,(expr,group) in enumerate(gates):
            for other,p in [('',group)]+gates[:j]:
                use=group&p&valid
                if len(use)<40:continue
                net=sum(d[q] for q in use);w=sum(d[q]>0 for q in use);l=sum(d[q]<0 for q in use)
                best.append((net,w-l,-len(use),action,expr,other,w,l))
    return [max(v for v in best if not v[5]),max(v for v in best if v[5])]
def run(src,base,dest,public):
    modes=test if public else dev
    b,rows=load(src,base,public)
    dest.mkdir(exist_ok=True,parents=True)
    tag='public' if public else 'dev'
    with (dest/('route-'+tag+'-raw.csv')).open('w') as f,(dest/('route-'+tag+'-summary.csv')).open('w') as sf:
        w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
        sw=csv.writer(sf,lineterminator='\n');sw.writerow(['case','ref',*modes,*[m+'_action' for m in modes]])
        for i in b:
            r=[rows[i,m] for m in modes]
            w.writerows(r);sw.writerow([i,b[i][0],*[a['length'] for a in r],*[a['chosen'] for a in r]])
    print('same seed',sum(len({rows[i,m]['beam'] for m in modes})==1 for i in b))
    for m in modes:
        r=[rows[i,m] for i in b];t=sorted(float(a['seconds']) for a in r)
        n=[len(a['path']) for a in r]
        print(m,round(st.mean(n),5),'actions',Counter(a['chosen'] for a in r),'decision mean max',round(st.mean(float(a['time']) for a in r),4),max(float(a['time']) for a in r),'mean p95 max late',round(st.mean(t),4),t[471],t[-1],sum(x>5 for x in t))
        if public:
            delta=[v-b[i][0] for v,i in zip(n,b)]
            print('error',100*st.mean(x/b[i][0] for i,x in zip(b,delta)),Counter(delta))
        diff=[len(rows[i,'orig']['path'])-len(rows[i,m]['path']) for i in b]
        print('vs orig W/T/L/net',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),sum(diff))
    if not public:print('rules',fit(rows,list(b)))
    if public:
        rng=random.Random(20261220)
        for m in ['beam','single','pair']:
            for i in b:
                a=rows[i,m]
                expected=int(m!='beam' and int(a['last'])==0 and (m=='single' or int(a['gap'])>20))
                check(int(a['chosen'])==expected,(i,m))
            for other in ['orig','beam']:
                if other==m:continue
                diff=[len(rows[i,other]['path'])-len(rows[i,m]['path']) for i in b]
                samples=sorted(sum(rng.choices(diff,k=len(b)))/len(b) for _ in range(10000))
                print(other,m,'W/T/L/net',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),sum(diff),'CI',samples[249],samples[9749])
            for act in [0,1]:
                sub=[i for i in b if int(rows[i,m]['chosen'])==act]
                if sub:print(m,act,len(sub),'net vs orig,beam',*[sum(len(rows[i,o]['path'])-len(rows[i,m]['path']) for i in sub) for o in ('orig','beam')])
        for late in [False,True]:
            sub=[i for i in b if (float(rows[i,'beam']['time'])>=1)==late]
            print('time>=1',late,len(sub),'net vs orig',sum(len(rows[i,'orig']['path'])-len(rows[i,'beam']['path']) for i in sub))
    else:
        for expr in ['single','pair']:
            chosen=[i for i in b if int(rows[i,'orig']['last'])==0 and (expr=='single' or int(rows[i,'orig']['gap'])>20)]
            print('training',expr,len(chosen),'time>=1',sum(float(rows[i,'orig']['time'])>=1 for i in chosen))
if __name__=='__main__':run(Path(sys.argv[1]),repo/'benchmarks',Path(sys.argv[2]),sys.argv[3]=='public')
