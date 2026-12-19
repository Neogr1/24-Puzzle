"""Score only replayable paths. Never substitute a best known upper bound for d*."""
import csv,sys,statistics
from pathlib import Path
from score_long_hard import replay,repo
def check(ok,tag):
    if not ok:raise ValueError(tag)
def score(suite,results,folder=None):
    base=Path(folder) if folder else repo/'benchmarks/uniform'
    ids={}
    for line in (base/(suite+'.txt')).read_text().splitlines():
        if line.strip() and not line.startswith('#'):
            i,d,*board=map(int,line.split())
            check(d==-1 and i not in ids and sorted(board)==list(range(25)),i)
            ids[i]=board
    with (base/'bounds.csv').open() as fp:
        limits={int(r['id']):(int(r['lower']),int(r['upper'])) for r in csv.DictReader(fp)}
    diffs=[];seen=set();best=proven=improved=0;low=[];high=[]
    with open(results) as fp:
        for r in csv.DictReader(fp):
            i=int(r['case'])
            check(i not in seen,i);seen.add(i)
            if i not in ids:continue
            path=r['path']
            if not path:
                check(r.get('found')=='0',i);continue
            check(r.get('found','1')=='1' and replay(ids[i],path),i)
            n=len(path);l,u=limits[i]
            check(0<l<=u and l<=n and (n-u)%2==0,i)
            best+=n<=u;proven+=n==l;improved+=n<u
            diffs.append(n-u)
            low.append(100*(n/min(n,u)-1));high.append(100*(n/l-1))
    check(set(ids)<=seen,'missing cases')
    print('cases',len(ids),'solved',len(diffs),'matched_or_beat_upper',best,'new_shorter',improved,'equal_to_lower',proven)
    if diffs:
        print('mean moves minus baseline upper',statistics.mean(diffs))
        print('mean relative error bounds (%) among solved',statistics.mean(low),statistics.mean(high))
if __name__=='__main__':score(*sys.argv[1:])
