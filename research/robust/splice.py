"""Retrospective diagnosis. No new search, only exact shared states on recorded paths."""
from test32 import ROOT,statistics,csv,random_boards,replay
from pilot import check
from screen import sample
from collections import defaultdict
def states(board,path):
    b=board.copy()
    yield tuple(b)
    for m in path:
        z=b.index(24)
        q=z+dict(L=-1,R=1,U=-5,D=5)[m]
        b[z],b[q]=b[q],b[z]
        yield tuple(b)
def replacement(b,path,other):
    index=defaultdict(list)
    for j,x in enumerate(states(b,other)):index[x].append(j)
    pairs=[(i,j)for i,x in enumerate(states(b,path))for j in index[x]]
    return min(((k-i,i,k,j,l) for i,j in pairs for k,l in pairs if 0<=l-j<k-i),default=None)
def report(inputs,d,m):
    windows=[]
    for i,g in d.items():
        b=inputs[i]
        path=g[m]['path']
        if len(path)==min(len(r['path'])for r in g.values()):continue
        candidates=[]
        for a,r in g.items():
            if a==m:continue
            other=r['path']
            choice=replacement(b,path,other)
            if choice:
                w,left,right,start,end=choice
                merged=path[:left]+other[start:end]+path[right:]
                replay(b,merged)
                assert len(merged)<len(path)
                candidates.append(w)
        windows.append(min(candidates))
    if windows:
        print(m,'misses',len(windows),'median splice',statistics.median(windows),'up to 20/40/60/80',*[sum(w<=k for w in windows)for k in (20,40,60,80)],'sorted',sorted(windows))
def main():
    if not __debug__:raise RuntimeError('assertions required')
    folder=ROOT/'benchmarks/relative_robust'
    inputs={i:b for i,u,*b in random_boards()}
    controls=[ROOT/f'benchmarks/relative_transfer/pilot_{m}.csv'for m in (12,23,25)]
    d=check(controls,inputs,[12,23,25])
    if (folder/'early_4.csv').exists():
        e=check([folder/'early_4.csv'],{40000+i:b for i,b in inputs.items()},[33],walk_ids=False)
        for i,p in d.items():p.update(e[40000+i])
        report(inputs,d,33)
    else:report(inputs,d,25)
    if (folder/'holdout_env.csv').exists():
        rev=next(csv.DictReader(open(folder/'holdout_env.csv')))['revision']
        inputs={i:b for i,u,*b in sample(rev)}
        d=check(sorted(folder.glob('screen_*.csv')),inputs,[12,23,25,32],walk_ids=False)
        report(inputs,d,32)
if __name__=='__main__':main()
