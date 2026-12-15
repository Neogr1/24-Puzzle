import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=tuple(sys.argv[3:] or ['risk5','policy5','dual5'])
rows={m:load_rows(root,m,cases) for m in modes}
def q(r):return r['length'] if r['found'] else float('inf')
out={}
for m in modes:
    pairs=[(q(rows[m][i]),q(rows[modes[0]][i])) for i in cases]
    v={'wtl_vs_'+modes[0]:[sum(a<b for a,b in pairs),sum(a==b for a,b in pairs),sum(a>b for a,b in pairs)]}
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
    v['warm_expanded']=sum(int(r['warm_exp']) for r in raw)
    if 'policy_passes' in raw[0]:
        for field in ('policy_passes','policy_gain'):
            v[field]=sum(int(r[field]) for r in raw)
        v['policy_boards']=sum(int(r['policy_passes'])>0 for r in raw)
        v['policy_improved']=sum(int(r['policy_gain'])>0 for r in raw)
        assert all(0<=int(r['policy_passes'])<=int(r['beam_passes']) and int(r['policy_gain'])%2==0 for r in raw)
    out[m]=v
print(json.dumps(out,indent=2))
