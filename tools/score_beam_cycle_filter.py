import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('guard100','cycle18','cycle20')
rows={m:load_rows(root,m,cases) for m in modes}
def q(r):return r['length'] if r['found'] else float('inf')
out={}
for m in modes:
    raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
    assert len(raw)==len(cases)
    for r in raw:
        gain=int(r['repair_gain']);assert gain>=0 and gain%2==0
        if int(r['found']):assert int(r['repair_initial'])-int(r['length'])==gain
        assert 0<=int(r['repeat_pruned'])<=int(r['beam_duplicate']) and int(r['repeat_pruned'])<=int(r['repeat_queries'])
        if m=='guard100':assert int(r['repeat_queries'])==0
    out[m]={'wtl':[sum(q(rows[m][i])<q(rows['guard100'][i]) for i in cases),sum(q(rows[m][i])==q(rows['guard100'][i]) for i in cases),sum(q(rows[m][i])>q(rows['guard100'][i]) for i in cases)],'direct_improved':sum(int(r['repair_gain'])>0 for r in raw),'direct_gain':sum(int(r['repair_gain']) for r in raw),'mean_repair_seconds':sum(float(r['repair_seconds']) for r in raw)/len(raw),'max_repair_seconds':max(float(r['repair_seconds']) for r in raw),'repair_nodes':sum(int(r['repair_nodes']) for r in raw),'over_5s':sum(float(r['seconds'])>5 for r in raw),**{k:sum(int(r[k]) for r in raw) for k in ('repeat_queries','repeat_pruned','repeat_writes','repeat_collisions','beam_expanded','beam_duplicate')}}
print(json.dumps(out,indent=2))
