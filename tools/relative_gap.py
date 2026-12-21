"""Identify paired relative-error differences without assuming unknown optima."""
import csv,sys,random
from pathlib import Path
from collections import defaultdict
from statistics import mean
from score_warm_live import load,repo,modes,check
def relative(delta,lo,hi):
    check(0<lo<=hi,(delta,lo,hi))
    return tuple(sorted((100*delta/hi,100*delta/lo)))
def main(src,dest):
    rows,boards=load(src)
    base={}
    for p in ('benchmarks/uniform/bounds.csv','docs/research/segment-records.csv'):
        for a in csv.DictReader((repo/p).open()):
            i=int(a['id'])
            if ('random',i) not in boards:continue
            l,u=base.get(i,(1,1000))
            base[i]=(max(l,int(a['lower'])),min(u,int(a['upper'])))
    dest.mkdir(parents=True,exist_ok=True)
    pairs=[('warm','live20'),('orig','live20'),('live24','live20')]
    for g in ('public','random'):
        ids=[i for group,i in boards if group==g]
        byhost=defaultdict(lambda:defaultdict(list))
        gaps=defaultdict(list)
        with (dest/f'gap-{g}.csv').open('w') as f:
            w=csv.writer(f,lineterminator='\n')
            w.writerow(['case','lower','upper',*modes,*[a+'_'+b+'_'+side for a,b in pairs for side in ('low','high')]])
            for i in ids:
                r={m:rows[g,i,m] for m in modes}
                ref=boards[g,i][1]
                l,u=base[i] if g=='random' else (ref,ref)
                n={m:a['n'] for m,a in r.items()}
                l=max(l,*(int(a['lower']) for a in r.values()))
                u=min(u,*n.values())
                l+=(u-l)%2
                check(0<l<=u and all((v-u)%2==0 for v in n.values()),(g,i))
                line=[i,l,u,*n.values()]
                gaps['distance'].append((l,u))
                for m in modes:
                    gaps[m].append((100*(n[m]-u)/u,100*(n[m]-l)/l))
                for a,b in pairs:
                    x=relative(n[a]-n[b],l,u)
                    byhost[a,b][r[a]['shard']].append(x)
                    gaps[a,b].append(x)
                    line.extend(round(v,9) for v in x)
                w.writerow(line)
        print(g,'exact',sum(l==u for l,u in gaps['distance']))
        for key,v in gaps.items():
            print(key,'bounds',*[round(mean(z),6) for z in zip(*v)])
        for key,hosts in byhost.items():
            check(len(hosts)==16 and all(len(h)==31 for h in hosts.values()),key)
            clusters=[tuple(mean(z) for z in zip(*h)) for h in hosts.values()]
            rng=random.Random(20261230)
            sample=[rng.choices(clusters,k=16) for _ in range(10000)]
            print(key,'outer percentiles',*[round(sorted(sum(x[k] for x in h)/16 for h in sample)[j],6) for k,j in [(0,249),(1,9749)]])
if __name__=='__main__':main(Path(sys.argv[1]),Path(sys.argv[2]))
