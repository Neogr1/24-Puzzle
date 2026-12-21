"""Quality-only simulation on nonexact Guard100 outputs. No timing extrapolation."""
from path_audit import walk
import sys,pathlib,csv,collections,statistics
rows={'D'+r['case']:r for f in pathlib.Path(sys.argv[1]).glob('deepcubea496_5s/guard100_*.csv') for r in csv.DictReader(f.open())}
assert len(rows)==496
best={k:int(r['length']) for k,r in rows.items()}
opt={k:int(r['known_optimal']) for k,r in rows.items()}
for k,r in rows.items():
    assert len(r['path'])==best[k]
    walk(r['board'],r['path'])
if len(sys.argv)==2:
    for k in sorted(rows,key=lambda s:int(s[1:])):
        if best[k]>opt[k]:print(k,best[k],rows[k]['board'])
else:
    data=collections.defaultdict(dict)
    for f in sys.argv[2:]:
        for k,w,flip,period,u,count,t,path in csv.reader(open(f)):
            assert int(u)==best[k] and best[k]>opt[k]
            if path:
                walk(rows[k]['board'],path)
                assert opt[k]<=len(path)<int(u)
            data[(int(w),int(flip),int(period))][k]=len(path) if path else int(u)
    for m,v in data.items():
        assert len(v)==131
        print(m,collections.Counter(v.get(k,best[k])-opt[k] for k in rows))
    d=[min(v.get(k,best[k]) for v in data.values())-opt[k] for k in rows]
    print('combined',collections.Counter(d),statistics.mean(d))
