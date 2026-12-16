import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=("rev8","revlook1","revlook2")
rows={m:load_rows(root,m,cases) for m in modes}
raw={m:{int(r["case"]):r for f in root.glob(m+"_*.csv") for r in csv.DictReader(f.open())} for m in modes}
out={}
for m in modes:
    assert set(raw[m])==set(cases)
    a=raw[m];b=raw["rev8"]
    v={}
    for stage,key in [("beam","beam_seed"),("reverse","reverse_gain"),("final","length")]:
        def length(r):
            if stage=="reverse":return int(r["beam_seed"])-int(r["reverse_gain"])
            return int(r[key])
        delta=[length(a[i])-length(b[i]) for i in cases]
        v[stage]={"wtl":[sum(x<0 for x in delta),sum(x==0 for x in delta),sum(x>0 for x in delta)],"net_moves_saved":-sum(delta)}
    for k in ("look_layers","look_candidates","look_evals","look_swaps","look_ns"):
        v[k]=sum(int(r[k]) for r in a.values())
    assert v["look_swaps"]*2<=v["look_candidates"]
    if m=="rev8":assert v["look_evals"]==0
    out[m]=v
print(json.dumps(out,indent=2))
