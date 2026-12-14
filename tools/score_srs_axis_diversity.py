import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('mix3','adapt0','adapt6','adapt7')
rows={m:load_rows(root,m,cases) for m in modes}
out={}
def q(r):return r['length'] if r['found'] else float('inf')
for m in modes[1:]:
    raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
    assert len(raw)==len(cases)
    fields=('expanded','legal','inverse','duplicate','axis_pruned','bound','enqueued','dropped','passes','layers','improvements','soft_ranked','soft_outside','axis_reserved','axis_diverse_layers')
    sums={k:sum(int(r[k]) for r in raw) for k in fields}
    for r in raw:
        assert int(r['legal'])==sum(int(r[k]) for k in ('inverse','duplicate','axis_pruned','bound','enqueued'))
        assert int(r['axis_pruned'])==0 and int(r['soft_ranked'])==0 and int(r['axis_diverse_layers'])<=int(r['layers'])
        if m=='adapt0':assert int(r['axis_reserved'])==0
    out[m]={'totals':sums,'legal_per_exp':sums['legal']/max(1,sums['expanded']),
        'enqueued_per_exp':sums['enqueued']/max(1,sums['expanded']),
        'axis_prune_fraction':sums['axis_pruned']/max(1,sums['legal']-sums['inverse']),
        'wtl':{base:[sum(q(rows[m][i])<q(rows[base][i]) for i in cases),sum(q(rows[m][i])==q(rows[base][i]) for i in cases),sum(q(rows[m][i])>q(rows[base][i]) for i in cases)] for base in ('mix3','adapt0')}}
print(json.dumps(out,indent=2))
