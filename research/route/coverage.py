"""Maximum coverage on selected residuals. No wall-clock limit, no claims on unseen inputs."""
import csv
from pathlib import Path
from collections import defaultdict

def optimize(hits,mask):
    dp={0:()}
    for k,h in sorted(hits.items()):
        for old,seq in list(dp.items()):
            nxt=old|(h&mask)
            if nxt==old:continue
            new=seq+(k,)
            if nxt not in dp or (len(new),new)<(len(dp[nxt]),dp[nxt]):dp[nxt]=new
    return [min(((-h.bit_count(),len(s),s) for h,s in dp.items() if len(s)<=n)) for n in range(1,9)]
def main():
    with open(Path(__file__).resolve().parents[2]/'benchmarks/relative_route/probes.csv') as f:
        rows=list(csv.DictReader(f))
    ids=sorted({int(r['case'])for r in rows})
    assert len(ids)==20 and len(rows)==1920
    hits=defaultdict(int)
    for r in rows:
        key=tuple(int(r[k]) for k in ['width','group','first','period'])
        hits[key]|=bool(r['path'])<<ids.index(int(r['case']))
    mask=(1<<20)-1
    for w in [2048,6144,None]:
        sub={k:h for k,h in hits.items() if w is None or k[0]==w}
        best=optimize(sub,mask)
        held=[optimize(sub,mask^(1<<i)) for i in range(20)]
        print(w,'in sample',[-x[0] for x in best])
        print(w,'leave one out',[sum(any(sub[k]&(1<<i) for k in held[i][n][2])for i in range(20))for n in range(8)])
        print('cover',best[-1])
if __name__=='__main__':main()
