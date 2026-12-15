import csv,statistics,sys,json
from collections import defaultdict
rows=defaultdict(list)
for r in csv.DictReader(open(sys.argv[1])):rows[r["suite"]].append({k:int(v) for k,v in r.items() if k!="suite"})
assert set(rows)=={"bfs10","korf50","own100","uniform1000"}
assert len(rows["korf50"])==50 and len(rows["own100"])==100 and len(rows["uniform1000"])==1000
out={}
for suite,rs in rows.items():
    out[suite]={}
    print("##",suite,len(rs))
    print("|Bound|Mean|Raised vs base|Mean gain|Max gain|")
    print("|---|---:|---:|---:|---:|")
    for k in ["base","scalar","near_group","near_disjoint","near_fractional","all_group","all_disjoint","all_fractional","all_integer","axis_integer","axis_inversion"]:
        gain=[r[k]-r["base"] for r in rs]
        assert min(gain)>=0
        assert all(r["known"]<0 or r[k]<=r["known"] for r in rs)
        a=dict(mean=statistics.mean(r[k] for r in rs),raised=sum(x>0 for x in gain),mean_gain=statistics.mean(gain),max_gain=max(gain))
        out[suite][k]=a
        print(f'|{k}|{a["mean"]:.4f}|{a["raised"]}|{a["mean_gain"]:.4f}|{a["max_gain"]}|')
    for k in ["axis_visits","axis_unknown","axis_ns","inv_visits","inv_unknown","inv_ns","integer_visits","integer_unknown","near_constraints","all_constraints","near_lookups","all_lookups","near_cover_visits","all_cover_visits","base_ns","scalar_ns","near_ns","all_ns"]:
        out[suite][k]=statistics.mean(r[k] for r in rs)
    gain=[r["all_integer"]-r["all_fractional"] for r in rs]
    assert min(gain)>=0
    out[suite]["integer_increment"]={"raised":sum(x>0 for x in gain),"mean_gain":statistics.mean(gain),"max_gain":max(gain)}
    for a,b in [("axis_integer","all_integer"),("axis_inversion","axis_integer")]:
        gains=[r[a]-r[b] for r in rs]
        assert min(gains)>=0
        out[suite][a+"_increment"]={"raised":sum(x>0 for x in gains),"mean_gain":statistics.mean(gains),"max_gain":max(gains)}
    print(json.dumps(out[suite],indent=2))
open("results/metrics.json","w").write(json.dumps(out,indent=2)+"\n")
