import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('warm2','guard100','seed1g','seed2g')
rows={m:load_rows(root,m,cases) for m in modes}
def q(r):return r['length'] if r['found'] else float('inf')
out={}
for m in modes:
    raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
    assert len(raw)==len(cases)
    v={'wtl':{base:[sum(q(rows[m][i])<q(rows[base][i]) for i in cases),sum(q(rows[m][i])==q(rows[base][i]) for i in cases),sum(q(rows[m][i])>q(rows[base][i]) for i in cases)] for base in ('warm2','guard100')},'over_5s':sum(float(r['seconds'])>5 for r in raw)}
    if m!='warm2':
        for r in raw:
            if int(r['beam_seed'])>=0:assert int(r['found']) and int(r['length'])<=int(r['beam_seed'])
        v['seed_improved']=sum(int(r['beam_seed'])>=0 and int(r['length'])<int(r['beam_seed']) for r in raw)
        v['seed_gain']=sum(int(r['beam_seed'])-int(r['length']) for r in raw if int(r['beam_seed'])>=0)
    out[m]=v
print(json.dumps(out,indent=2))
