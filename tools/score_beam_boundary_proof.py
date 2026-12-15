import csv,sys,statistics,json
from pathlib import Path
rows=[{k:int(v) for k,v in r.items()} for r in csv.DictReader(open(sys.argv[1]))]
assert len(rows)==454 and len({r["case"] for r in rows})==454
lost=[r for r in rows if r["first_drop"]]
assert all(r["solution"]>=r["reference"] for r in rows)
for r in lost:
    assert r["teacher_int"]<=r["reference"]-r["first_drop"]
    assert 0<=r["base_dead"]<=r["fast_dead"]<=r["int_dead"]<=r["retained"]
    assert 0<=r["loose_fast_dead"]<=r["loose_int_dead"]<=r["retained"]
out={}
for name,rs in [("all_lost",lost),("early_40",[r for r in lost if r["first_drop"]<=40]),("equal_h",[r for r in lost if r["h_delta"]==0]),("higher_h",[r for r in lost if r["h_delta"]>0])]:
    n=sum(r["retained"] for r in rs)
    a={"boards":len(rs),"retained":n,"median_loss_depth":statistics.median(r["first_drop"] for r in rs) if rs else None}
    for k in ["base_dead","fast_dead","int_dead","loose_fast_dead","loose_int_dead"]:
        a[k]=sum(r[k] for r in rs)
        a[k+"_rate"]=a[k]/max(1,n)
        a[k+"_boards"]=sum(r[k]>0 for r in rs)
    a["fast_ns_per_eval"]=sum(r["fast_ns"] for r in rs)/max(1,n)
    a["integer_ns_per_eval"]=sum(r["int_ns"] for r in rs)/max(1,n)
    out[name]=a
print("PASS 454 replayed selected witnesses; diagnostic only")
print(json.dumps(out,indent=2))
Path("results/metrics.json").write_text(json.dumps(out,indent=2)+"\n")
