import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('seed5','frontier32','treeopen','treecover')
rows={m:load_rows(root,m,cases) for m in modes}
def q(r):return r['length'] if r['found'] else float('inf')
out={}
for m in modes:
    pairs=[(q(rows[m][i]),q(rows['seed5'][i])) for i in cases]
    v={'wtl_vs_seed5':[sum(a<b for a,b in pairs),sum(a==b for a,b in pairs),sum(a>b for a,b in pairs)]}
    if True:
        raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
        assert len(raw)==len(cases)
        v['seed_found']=sum(int(r['beam_seed'])>=0 for r in raw)
        for r in raw:
            if int(r['beam_seed'])>=0:assert int(r['found']) and int(r['length'])<=int(r['beam_seed'])
        v['seed_improved']=sum(int(r['beam_seed'])>=0 and int(r['length'])<int(r['beam_seed']) for r in raw)
        v['seed_gain']=sum(int(r['beam_seed'])-int(r['length']) for r in raw if int(r['beam_seed'])>=0)
        v['mean_beam_seconds']=sum(float(r['beam_seconds']) for r in raw)/len(raw)
        v['switch_reasons']={str(i):sum(int(r['switch_reason'])==i for r in raw) for i in range(5)}
        v['prefix_count']=sum(int(r['prefix_count']) for r in raw)
        v['imported_nodes']=sum(int(r['imported_nodes']) for r in raw)
        v['import_seconds']=sum(float(r['import_seconds']) for r in raw)
        v['tree_nodes']=sum(int(r['tree_nodes']) for r in raw)
        v['imported_closed']=sum(int(r['imported_closed']) for r in raw)
        assert all(0<=int(r['imported_closed'])<=int(r['imported_nodes']) for r in raw)
        if m!='treecover':assert v['imported_closed']==0
        v['warm_expanded']=sum(int(r['warm_exp']) for r in raw)
    out[m]=v
print(json.dumps(out,indent=2))
