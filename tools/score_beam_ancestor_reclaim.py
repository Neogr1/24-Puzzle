import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('wide256','reclaim256','reclaim512')
rows={m:load_rows(root,m,cases) for m in modes}
def q(r):return r['length'] if r['found'] else float('inf')
out={}
for m in modes:
    pairs=[(q(rows[m][i]),q(rows['wide256'][i])) for i in cases]
    v={'wtl_vs_wide256':[sum(a<b for a,b in pairs),sum(a==b for a,b in pairs),sum(a>b for a,b in pairs)]}
    if True:
        raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
        assert len(raw)==len(cases)
        v['seed_found']=sum(int(r['beam_seed'])>=0 for r in raw)
        for r in raw:
            if int(r['beam_seed'])>=0:assert int(r['found']) and int(r['length'])<=int(r['beam_seed'])
        v['seed_improved']=sum(int(r['beam_seed'])>=0 and int(r['length'])<int(r['beam_seed']) for r in raw)
        v['seed_gain']=sum(int(r['beam_seed'])-int(r['length']) for r in raw if int(r['beam_seed'])>=0)
        v['max_width']=max(int(r['max_width']) for r in raw)
        v['reached_128k']=sum(int(r['max_width'])>=131072 for r in raw)
        v['reached_256k']=sum(int(r['max_width'])>=262144 for r in raw)
        v['reached_512k']=sum(int(r['max_width'])>=524288 for r in raw)
        for k in ('arena_reclaims','arena_reclaimed','arena_scanned','arena_cap_hits'):v[k]=sum(int(r[k]) for r in raw)
        v['arena_seconds']=sum(float(r['arena_seconds']) for r in raw)
        assert v['arena_reclaimed']<=v['arena_scanned']
        if m=='wide256':assert v['arena_reclaims']==0
        v['warm_expanded']=sum(int(r['warm_exp']) for r in raw)
    out[m]=v
print(json.dumps(out,indent=2))
