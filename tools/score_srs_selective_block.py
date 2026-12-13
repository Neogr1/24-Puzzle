import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('mix3','block4','select8','select16')
rows={m:load_rows(root,m,cases) for m in modes}
out={}
def q(r):return r['length'] if r['found'] else float('inf')
for m in modes[1:]:
    raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
    assert len(raw)==len(cases)
    fields=('expanded','legal','inverse','duplicate','axis_pruned','bound','enqueued','dropped','passes','layers','improvements','screened')
    sums={k:sum(int(r[k]) for r in raw) for k in fields}
    for r in raw:
        assert int(r['legal'])==sum(int(r[k]) for k in ('inverse','duplicate','axis_pruned','bound','enqueued','screened'))
    out[m]={'totals':sums,'macro_candidates_per_exp':sums['legal']/max(1,sums['expanded']),
        'macro_enqueued_per_exp':sums['enqueued']/max(1,sums['expanded']),
        'screened_fraction':sums['screened']/max(1,sums['legal']-sums['inverse']), 'axis_prune_fraction':sums['axis_pruned']/max(1,sums['legal']-sums['inverse']),
        'wtl':{base:[sum(q(rows[m][i])<q(rows[base][i]) for i in cases),sum(q(rows[m][i])==q(rows[base][i]) for i in cases),sum(q(rows[m][i])>q(rows[base][i]) for i in cases)] for base in ('mix3','block4')}}
print(json.dumps(out,indent=2))
