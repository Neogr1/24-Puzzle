import sys,csv,statistics
from pathlib import Path
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'research/transfer'))
from trace import rows,replay
dest=root/'benchmarks/relative_taper'
def run(files):
    cases={i:(u,b[:-5])for i,u,*b in rows()}
    target=dest/'cut.csv'
    raw={}
    for f in files or [target]:
        for r in csv.DictReader(open(f)):
            i,d,k=key=tuple(int(r[n])for n in ('case','cutoff','ratio'))
            assert key not in raw
            u,b=cases[i]
            if r['path']:
                replay(b,r['path'])
                assert len(r['path'])==u-2
            raw[key]=r
    params=[(181,1)]+[(d,k)for k in (8,32)for d in range(16,73,4)]
    assert set(raw)=={(i,d,k) for i in cases for d,k in params}
    assert all(raw[i,181,1]['path'] for i in cases)
    for i in cases:
        base=int(raw[i,181,1]['expanded'])
        options=[(int(raw[i,d,k]['expanded']),d,k)for d,k in params if raw[i,d,k]['path']]
        cost,d,k=min(options)
        print(i,'best',d,k,round(cost/base,4),'success',[(d,k)for _,d,k in options][:12])
    for d,k in params:
        vals=[raw[i,d,k]for i in cases]
        if sum(bool(r['path'])for r in vals)>=6:
            print(d,k,'miss',[r['case']for r in vals if not r['path']],'expanded',sum(int(r['expanded'])for r in vals),'seconds',round(sum(float(r['seconds'])for r in vals),2))
    if files:
        with open(target,'w') as f:
            w=csv.DictWriter(f,list(vals[0]),lineterminator='\n')
            w.writeheader();w.writerows(raw[q]for q in sorted(raw))
if __name__=='__main__':run(sys.argv[1:])
