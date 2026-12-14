#!/usr/bin/env python3
"""Frozen one-factor screening and held-out confirmation; mixed exact/unknown cohorts."""
import csv,json,sys,statistics
from pathlib import Path
from score_quality import read_corpus,load_rows,resources
CFG=json.loads(Path("tools/rev_tune_grid.json").read_text())
BASE=CFG["baseline"]
def encode(a):return "t%dr%dw%dp%dc%dk%d"%tuple(a)
stage,root,corpus=sys.argv[1:4];root=Path(root)
cases,sha=read_corpus(corpus)
if stage=="screen":
    modes=[m["id"] for m in CFG["modes"]]
elif stage=="validate":
    modes=Path(sys.argv[4]).read_text().split()
else:raise ValueError(stage)
assert modes[0]==BASE and len(modes)==len(set(modes))
rows={m:load_rows(root,m,cases) for m in modes}
known=[i for i,(d,_) in cases.items() if d>=0];unknown=[i for i in cases if i not in known]
assert len(known)==len(unknown)==50
def pair(a,b,ids):
    delta=[a[i]["length"]-b[i]["length"] for i in ids]
    return {"mean_delta":statistics.mean(delta),"wtl":[sum(d<0 for d in delta),sum(d==0 for d in delta),sum(d>0 for d in delta)]}
stats={}
for m in modes:
    a=rows[m]; solved=sum(r["found"] for r in a.values())
    res=resources(root,m,a)
    raw=[r for f in root.glob(m+"_*.csv") for r in csv.DictReader(f.open())]
    assert len(raw)==len(cases)
    assert all(int(r["beam_seed"])<0 or (int(r["found"]) and int(r["length"])<=int(r["beam_seed"])) for r in raw)
    times=[r["seconds"] for r in a.values()]
    v=dict(solved=solved,exact=sum(a[i]["found"] and a[i]["length"]==cases[i][0] for i in known),
        mean_extra=statistics.mean(a[i]["length"]-cases[i][0] for i in known) if solved==len(cases) else None,
        mean_unknown=statistics.mean(a[i]["length"] for i in unknown) if solved==len(cases) else None,
        mean_seconds=statistics.mean(times),max_seconds=max(times),over_30=sum(t>30 for t in times),
        max_rss_mib=res["max_rss_mib"],reverse_attempted=sum(int(r["corner_cut"])>=0 for r in raw),
        reverse_improved=sum(int(r["reverse_gain"])>0 for r in raw),
        reverse_gain=sum(int(r["reverse_gain"]) for r in raw),
        mean_reverse_seconds=statistics.mean(float(r["reverse_seconds"]) for r in raw),
        mean_beam_seconds=statistics.mean(float(r["beam_seconds"]) for r in raw))
    v["eligible"]=solved==len(cases) and res["rss_complete"] and res["max_rss_mib"]<=2048 and max(times)<=30.25
    if solved==len(cases) and all(r["found"] for r in rows[BASE].values()):
        v.update(all=pair(a,rows[BASE],list(cases)),known=pair(a,rows[BASE],known),unknown=pair(a,rows[BASE],unknown))
    stats[m]=v
def rank(m):
    v=stats[m];return (not v["eligible"],v.get("all",{}).get("mean_delta",float("inf")),-v["exact"],v["mean_seconds"],v["max_rss_mib"] or float("inf"),m)
ordered=sorted(modes,key=rank)
print(f"## {stage}: {corpus}, {len(cases)} boards, SHA256 {sha}")
print("| Config | Solved | Exact/50 | Extra | Unknown mean | Delta vs base | W/T/L | Mean time | Max RSS MiB | Eligible |")
print("|---|---:|---:|---:|---:|---:|---|---:|---:|---|")
for m in ordered:
    v=stats[m];d=v.get("all",{})
    print(f'| {m} | {v["solved"]} | {v["exact"]} | {v["mean_extra"]} | {v["mean_unknown"]} | {d.get("mean_delta")} | {d.get("wtl")} | {v["mean_seconds"]:.3f} | {v["max_rss_mib"]} | {v["eligible"]} |')
result={"stage":stage,"corpus":corpus,"sha256":sha,"stats":stats,"ranking":ordered}
if stage=="screen":
    assert stats[BASE]["eligible"],"baseline resource/coverage gate"
    base=CFG["modes"][0]["values"];joint=list(base);effects={}
    for i,f in enumerate(CFG["fields"]):
        local=[m for m in CFG["modes"] if all(m["values"][j]==base[j] for j in range(len(base)) if j!=i)]
        best=min((m["id"] for m in local),key=rank)
        # Adopt a marginal value only if paired mean strictly improves.
        if stats[best]["eligible"] and stats[best]["all"]["mean_delta"]<0:
            joint[i]=next(m["values"][i] for m in local if m["id"]==best)
        effects[f]=[dict(config=m["id"],value=m["values"][i],stats=stats[m["id"]]) for m in local]
    picks=[BASE]
    for m in ordered:
        if m!=BASE and stats[m]["eligible"] and len(picks)<3:picks.append(m)
    joint_id=encode(joint)
    if joint[0]+joint[1]<28 and joint_id not in picks:picks.append(joint_id)
    for m in ordered:
        if len(picks)>=4:break
        if m not in picks and stats[m]["eligible"]:picks.append(m)
    result.update(effects=effects,joint=joint_id,validation_candidates=picks)
    Path("selection").mkdir(exist_ok=True)
    Path("selection/candidates.txt").write_text("\n".join(picks)+"\n")
    print("Frozen validation candidates:",picks)
    Path("selection/screen.json").write_text(json.dumps(result,indent=2,allow_nan=False)+"\n")
else:
    print("Confirmation only; no automatic production promotion.")
(root/"tuning_metrics.json").write_text(json.dumps(result,indent=2,allow_nan=False)+"\n")
