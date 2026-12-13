import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('warm2','splice0','splice2')
rows={m:load_rows(root,m,cases) for m in modes}
out={}
for m in modes:
    raw={}
    for f in root.glob(m+'_*.csv'):
        for r in csv.DictReader(f.open()):
            i=int(r['case']);assert i not in raw
            init=int(r['repair_initial_length']);gain=int(r['repair_gain'])
            assert gain>=0 and gain%2==0 and init-gain==int(r['length'])
            raw[i]=r
    assert set(raw)==set(cases)
    def quality(r):return r['length'] if r['found'] else float('inf')
    pairs=[(quality(rows[m][i]),quality(rows['warm2'][i])) for i in cases]
    out[m]={'wtl':[sum(a<b for a,b in pairs),sum(a==b for a,b in pairs),sum(a>b for a,b in pairs)],
        'repair_improved':sum(int(r['repair_gain'])>0 for r in raw.values()),
        'repair_gain':sum(int(r['repair_gain']) for r in raw.values()),
        'mean_repair_seconds':sum(float(r['repair_seconds']) for r in raw.values())/len(raw),
        'repair_nodes':sum(int(r['repair_nodes']) for r in raw.values()),
        'inline_calls':sum(int(r['inline_repair_calls']) for r in raw.values()),
        'inline_gain':sum(int(r['inline_repair_gain']) for r in raw.values()),
        'inline_improved':sum(int(r['inline_repair_gain'])>0 for r in raw.values()),
        'mean_inline_seconds':sum(float(r['inline_repair_seconds']) for r in raw.values())/len(raw),
        'inline_nodes':sum(int(r['inline_repair_nodes']) for r in raw.values()),
        'splice_calls':sum(int(r['splice_calls']) for r in raw.values()),
        'splice_lookups':sum(int(r['splice_lookups']) for r in raw.values()),
        'splice_hits':sum(int(r['splice_hits']) for r in raw.values()),
        'splice_gain':sum(int(r['splice_gain']) for r in raw.values()),
        'splice_improved':sum(int(r['splice_gain'])>0 for r in raw.values()),
        'mean_splice_seconds':sum(float(r['splice_seconds']) for r in raw.values())/len(raw),
        'changed_cases':[i for i,r in sorted(raw.items()) if int(r['splice_gain'])>0]}
print(json.dumps(out,indent=2))
