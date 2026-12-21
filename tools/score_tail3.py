"""Validate standalone runs. Prior solution files are not input to either solver."""
from score_tail import groups,ci,check,readlines,repo,md,wtl,corner,replay,cases,relative
from score_tail2 import panel
from collections import Counter
from pathlib import Path
import csv,sys,math,random,statistics as st
fields='case ref group shard mode slot cpu prefix elapsed lower expanded maxrss_kib source cut seed path'.split()

def mcnemar(d):
    a,_,b,_=wtl(d);n=a+b
    return min(1,2*sum(math.comb(n,k) for k in range(min(a,b)+1))/2**n)
def audit(src,sets=None,candidate='backbeam'):
    policies=('warm',candidate)
    sets=sets or (readlines('deepcubea496'),readlines('uniform/reserve496')[384:])
    boards={}
    for g,ls in enumerate(sets):
        for j,line in enumerate(ls):
            i,ref,*b=map(int,line.split())
            boards[g,i]=j,ref,b
    prior={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'benchmarks/uniform/bounds.csv').open()) if int(a['id'])<=2048}
    rows={}
    for f in ([src] if src.is_file() else sorted(src.rglob('direct-*.csv'))):
        for raw in csv.reader(f.open()):
            if raw==fields:continue
            check(len(raw)==len(fields),f)
            a=dict(zip(fields,raw));i,g,m=int(a['case']),int(a['group']),a['mode']
            k=g,i,m;check(k not in rows and m in policies,k)
            j,d,b=boards[g,i]
            slot=int(a['slot'])
            check(int(a['shard'])==j%16 and int(a['ref'])==d,k)
            check(slot in (0,1) and policies[(j//16+j%16+g+slot)%2]==m,k)
            check(replay(b,a['path']) and 0<float(a['elapsed'])<7 and int(a['maxrss_kib'])>0,k)
            n=len(a['path']);l,u=prior[i] if g else (d,d)
            check(max(int(a['lower']),l)<=min(u,n) and (n-l)%2==0,k)
            s,cut=int(a['source']),int(a['cut'])
            check((s==-1 and cut==-1) or (0<=s<=3 and 0<=cut<=12),k)
            if m==candidate:
                seed=a['seed'];check(replay(b,seed) and len(seed)>=n and 0<float(a['prefix'])<=float(a['elapsed']),k)
                if candidate=='join':check(s==-1 and cut==-1,k)
                cp,z=corner(b,seed)
                if s==3:check(cp and z==cut,k)
                if 0<=s<3:check(not cp,k)
            else:check(not a['seed'] and float(a['prefix'])==0 and s==-1,k)
            a['n']=n;rows[k]=a
    check(len(boards)==sum(map(len,sets)) and len(rows)==2*len(boards),'incomplete')
    for g,i in boards:
        r=[rows[g,i,m] for m in policies]
        check(r[0]['cpu']==r[1]['cpu'] and max(int(a['lower']) for a in r)<=min(a['n'] for a in r),(g,i))
    return rows,boards
def run(src,dest,sets=None,candidate='backbeam'):
    policies=('warm',candidate)
    rows,bs=audit(src,sets,candidate)
    seen=[{int(l.split()[0]) for l in x[0]} for x in (cases(),panel())]
    check(len(set.union(*seen))==256,'public overlap')
    dest.mkdir(parents=True,exist_ok=True)
    for g,name in enumerate(groups):
        ids=[i for x,i in bs if x==g]
        def row(i,m):return rows[g,i,m]
        def diff(i):return row(i,'warm')['n']-row(i,candidate)['n']
        def exact(i,m):return int(row(i,m)['n']==bs[g,i][1])
        def match(i):return exact(i,candidate)-exact(i,'warm')
        with (dest/f'direct-{name}.csv').open('w') as fp,(dest/f'lengths-{name}.csv').open('w') as sf:
            w=csv.DictWriter(fp,fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
            t=csv.writer(sf,lineterminator='\n')
            t.writerow(['case','ref','warm','seed',candidate,'delta','source','cut'])
            for i in ids:
                r=[row(i,m) for m in policies];w.writerows(r)
                t.writerow([i,bs[g,i][1],r[0]['n'],len(r[1]['seed']),r[1]['n'],diff(i),r[1]['source'],r[1]['cut']])
        print(name,len(ids))
        for m in policies:
            rr=[row(i,m) for i in ids]
            times=sorted(float(a['elapsed']) for a in rr)
            rss=[int(a['maxrss_kib'])/1024 for a in rr]
            print(m,'mean',st.mean(a['n'] for a in rr),'avg/p95/max/late',st.mean(times),times[math.ceil(len(times)*.95)-1],max(times),sum(t>5 for t in times),'rss median/max',st.median(rss),max(rss),'proved',sum(int(a['lower'])==a['n'] for a in rr))
            if not g:
                print('errors',Counter(a['n']-int(a['ref']) for a in rr),'mean extra',st.mean(a['n']-int(a['ref']) for a in rr),'error%',st.mean(100*(a['n']/int(a['ref'])-1) for a in rr))
        d=[diff(i) for i in ids]
        print('vs warm',wtl(d),ci(d),'exact p',mcnemar(d))
        print('after seed',wtl([len(row(i,candidate)['seed'])-row(i,candidate)['n'] for i in ids]))
        print('by order',*[wtl([diff(i) for i in ids if int(row(i,'warm')['slot'])==s]) for s in range(2)])
        for cat in (('seed','earlier','none') if candidate=='backbeam' else ()):
            sub=[i for i in ids if ('seed' if row(i,candidate)['source']=='3' else 'none' if row(i,candidate)['source']=='-1' else 'earlier')==cat]
            print(cat,wtl([diff(i) for i in sub]))
        if not g:
            r=[match(i) for i in ids]
            print('exact change',wtl(r),ci(r),'p',mcnemar(r))
            for label,group in [('panel1',seen[0]),('panel2',seen[1]),('other',set(ids)-set.union(*seen))]:
                if not group.issubset(ids):continue
                print(label,*[sum(exact(i,m) for i in group) for m in policies],wtl([diff(i) for i in group]))
        else:
            gaps=[relative(diff(i),md(bs[g,i][2]),min(row(i,m)['n'] for m in policies)) for i in ids]
            print('MD gap',*[st.mean(z) for z in zip(*gaps)])
        print('cases',[(i,bs[g,i][1],*[row(i,m)['n'] for m in policies]) for i in sorted(ids,key=diff)[:4]+sorted(ids,key=diff)[-4:]])
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]))
