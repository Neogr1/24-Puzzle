import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('rev8','seedr2','seedr3','seedr2near')
rows={m:load_rows(root,m,cases) for m in modes}
def q(r):return r['length'] if r['found'] else float('inf')
out={}
for m in modes:
    pairs=[(q(rows[m][i]),q(rows['rev8'][i])) for i in cases]
    v={'wtl_vs_rev8':[sum(a<b for a,b in pairs),sum(a==b for a,b in pairs),sum(a>b for a,b in pairs)]}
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
        v['reverse_attempted']=sum(int(r['corner_cut'])>=0 for r in raw)
        v['reverse_improved']=sum(int(r['reverse_gain'])>0 for r in raw)
        v['reverse_gain']=sum(int(r['reverse_gain']) for r in raw)
        v['reverse_seconds']=sum(float(r['reverse_seconds']) for r in raw)
        v['reverse_expanded']=sum(int(r['reverse_exp']) for r in raw)
        v['root_strengthened']=sum(int(r['inverse_lower'])>int(r['forward_lower']) for r in raw)
        v['root_gain']=sum(max(0,int(r['inverse_lower'])-int(r['forward_lower'])) for r in raw)
        v['mean_forward_lower']=sum(int(r['forward_lower']) for r in raw)/len(raw)
        assert all(int(r['reverse_gain'])>=0 and int(r['reverse_gain'])%2==0 for r in raw)
        for k in ('bridge_used','bridge_cost','bridge_rejected','cycle_removed'):v[k]=sum(int(r[k]) for r in raw)
        assert v['bridge_rejected']<=v['bridge_used']<=v['reverse_attempted']
        if m=='rev8':assert v['bridge_used']==0
        v['independent_attempts']=sum(float(r['independent_seconds'])>0 for r in raw)
        v['independent_found']=sum(int(r['independent_seed'])>=0 for r in raw)
        v['independent_only']=sum(int(r['independent_seed'])>=0 and int(r['forward_seed'])<0 for r in raw)
        v['independent_won']=sum(int(r['independent_won']) for r in raw)
        for k in ('independent_gain','independent_exp'):v[k]=sum(int(r[k]) for r in raw)
        v['independent_seconds']=sum(float(r['independent_seconds']) for r in raw)
        for r in raw:
            seeds=[int(r[k]) for k in ('forward_seed','independent_seed') if int(r[k])>=0]
            assert int(r['beam_seed'])==(min(seeds) if seeds else -1)
            assert int(r['independent_won'])==int(int(r['independent_seed'])>=0 and (int(r['forward_seed'])<0 or int(r['independent_seed'])<int(r['forward_seed'])))
        if m=='rev8':assert not v['independent_attempts']
        v['warm_expanded']=sum(int(r['warm_exp']) for r in raw)
    out[m]=v
print(json.dumps(out,indent=2))
