"""Paired 5 second continuation trials. Check shared history, paths, and bounds."""
from pathlib import Path
from collections import Counter,defaultdict
import random,csv,sys,statistics as st
from score_live_width import readlines,wtl,check,repo,replay
from score_multi_path import corner
from relative_gap import relative
from audit_warm_live import md
modes=('live','resize','forward','reverse','rank8','backbeam')
fields='case ref group shard mode slot cpu spent elapsed lower low expanded prefix_changes extra passes changes which cut first_gain p512 p2048 p8192 seed path'.split()
history=('p512','p2048','p8192','seed')
groups=('public','random')
def cases():
    return (random.Random(20261221).sample(readlines('deepcubea496'),128),readlines('uniform/reserve496')[:192])
def ci(ds):
    means=[st.mean(ds[j::16]) for j in range(16)]
    r=random.Random(20261221)
    a=sorted(sum(r.choices(means,k=16))/16 for _ in range(10000))
    return round(a[249],5),round(a[9749],5)
def audit(src,sets,policies):
    boards={}
    for g,caseset in enumerate(sets):
        for j,line in enumerate(caseset):
            i,ref,*b=map(int,line.split())
            boards[g,i]=j,ref,b
    bounds={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'benchmarks/uniform/bounds.csv').open()) if int(a['id'])<=2048}
    rows={}
    for f in ([src] if src.is_file() else sorted(src.rglob('tail-*.csv'))):
        for raw in csv.reader(f.open()):
            if raw==fields:continue
            check(len(raw)==len(fields),f)
            a=dict(zip(fields,raw))
            i,g,m=int(a['case']),int(a['group']),a['mode']
            k=g,i,m
            check(k not in rows and m in policies,k)
            j,ref,b=boards[g,i]
            check(int(a['shard'])==j%16 and int(a['ref'])==ref,k)
            slot=int(a['slot'])
            check(0<=slot<len(policies) and policies[(slot+j//16+j%16+g)%len(policies)]==m,k)
            check(all(replay(b,a[x]) for x in ('seed','path')),k)
            check(all(not a[x] or replay(b,a[x]) for x in history),k)
            lens=[len(a[x]) for x in (*history,'path') if a[x]]
            check(lens==sorted(lens,reverse=True),k)
            n=lens[-1];lo,hi=(ref,ref) if ref>=0 else bounds[i]
            check(0<=int(a['lower'])<=int(a['low']) and max(lo,int(a['low']))<=min(hi,n) and (n-lo)%2==0,k)
            check(0<float(a['spent'])<=float(a['elapsed'])<7,k)
            gain=float(a['first_gain'])
            check((gain==-1 and n==len(a['seed'])) or (n<len(a['seed']) and float(a['spent'])<=gain<=float(a['elapsed'])),k)
            which,cut=-1,-1
            if m in ('reverse','backbeam'):
                for z in range(3,-1,-1):
                    p=a[history[z]]
                    if p and corner(b,p)[0] is not None:
                        which=z;cut=corner(b,p)[1];break
            check(which==int(a['which']),k)
            check(cut==int(a['cut']) or (a['cut']=='-1' and (float(a['spent'])>=4.5999 or int(a['lower'])==len(a['seed']))),k)
            if m=='live':check(a['changes']=='0',k)
            a['n']=n;rows[k]=a
    check(len(rows)==len(boards)*len(policies),len(rows))
    for g,i in boards:
        r=[rows[g,i,m] for m in policies]
        for x in ('spent','lower','prefix_changes','expanded','cpu',*history):
            check(len({a[x] for a in r})==1,(g,i,x))
        check(max(int(a['low']) for a in r)<=min(a['n'] for a in r),(g,i))
    return rows,boards
def run(src,dest,sets=None,policies=modes):
    rows,boards=audit(src,sets or cases(),policies)
    dest.mkdir(parents=True,exist_ok=True)
    for g,name in enumerate(groups):
        ids=[i for group,i in boards if group==g]
        def col(m):return [rows[g,i,m] for i in ids]
        live=col('live')
        seed=[len(a['seed']) for a in live]
        ref=[int(a['ref']) for a in live]
        with (dest/f'tail-{name}.csv').open('w') as fp,(dest/f'lengths-{name}.csv').open('w') as table:
            w=csv.DictWriter(fp,fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
            t=csv.writer(table,lineterminator='\n');t.writerow(['case','ref','spent','seed',*policies])
            for i,a in zip(ids,live):
                r=[rows[g,i,m] for m in policies];w.writerows(r)
                t.writerow([i,a['ref'],a['spent'],len(a['seed']),*[z['n'] for z in r]])
        print(name,len(ids),'seed',st.mean(seed),'exact',sum(n==r for n,r in zip(seed,ref)),'spent mean/max',st.mean(float(a['spent']) for a in live),max(float(a['spent']) for a in live),'shrunk',sum(int(a['prefix_changes'])>0 for a in live))
        for m in policies:
            r=col(m);t=[float(a['elapsed']) for a in r]
            n=[a['n'] for a in r];ds=[a['n']-b for a,b in zip(live,n)]
            gains=[p-q for p,q in zip(seed,n)]
            print(m,'mean',round(st.mean(n),6),'gains',wtl(gains),'vs_live',wtl(ds),'cluster',ci(ds),'time mean/max/late',round(st.mean(t),5),max(t),sum(v>5 for v in t),'changes',sum(int(a['changes'])>0 for a in r),'closed',sum(int(a['low'])==a['n'] for a in r))
            if g==0:
                print('errors',Counter(x-y for x,y in zip(n,ref)),'mean %',round(st.mean(100*(x-y)/y for x,y in zip(n,ref)),6))
            else:
                gap=[relative(d,md(boards[g,i][2]),min(v,a['n'])) for i,d,v,a in zip(ids,ds,n,live)]
                print('paired relative delta in pp',*[round(st.mean(z),6) for z in zip(*gap)])
            if m in ('reverse','backbeam'):
                for typ in ('seed','earlier','missing'):
                    keep=[j for j,a in enumerate(r) if ('seed' if a['which']=='3' else 'missing' if a['which']=='-1' else 'earlier')==typ]
                    print(typ,'gain',wtl([gains[j] for j in keep]),'vs_live',wtl([ds[j] for j in keep]))
        best=[min(rows[g,i,m]['n'] for m in policies) for i in ids]
        print('diagnostic only',st.mean(best),wtl([a['n']-b for a,b in zip(live,best)]))
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]))
