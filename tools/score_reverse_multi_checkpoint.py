import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('rev8','revshort4','revmulti4','revmulti6')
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
        for k in ('reverse_calls','alt_tested','alt_gain','first_gain'):v[k]=sum(int(r[k]) for r in raw)
        v['alt_attempted']=sum(int(r['alt_cut'])>=0 for r in raw)
        v['alt_improved']=sum(int(r['alt_gain'])>0 for r in raw)
        v['alt_seconds']=sum(float(r['alt_seconds']) for r in raw)
        assert all(int(r['first_gain'])+int(r['alt_gain'])==int(r['reverse_gain']) for r in raw)
        assert all(0<=int(r['reverse_calls'])<=2 for r in raw)
        if m in ('rev8','revshort4'):assert v['alt_attempted']==0
        v['warm_expanded']=sum(int(r['warm_exp']) for r in raw)
    out[m]=v
print(json.dumps(out,indent=2))
