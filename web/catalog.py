"""Measured solver presets. Keep exact configuration, corpus, run and budget together."""
import csv
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
# Each row maps an actual historical benchmark to executable settings.
SOURCES=(
    ("direct_zero_summary.csv",47652196596,{
        "block":("dual","adaptive",3000000,"Block Dual"),
        "direct":("directdual","adaptive",3000000,"Direct Dual"),
        "lazy":("lazydual","adaptive",3000000,"Lazy Dual"),
        "combined":("fastdual","adaptive",3000000,"Direct + Lazy Dual"),
        "single":("zero","adaptive",3000000,"Direct + Lazy Single"),
    }),
    ("portfolio_summary.csv",47654744973,{
        "block3":("dual","adaptive",3000000,"Block Dual"),
        "combined3":("fastdual","adaptive",3000000,"Direct + Lazy Dual"),
        "portfolio3":("fastdual","portfolio",3000000,"Portfolio Dual · 3M"),
        "combined5":("fastdual","adaptive",5000000,"Direct + Lazy Dual · 5M"),
        "portfolio5":("fastdual","portfolio",5000000,"Portfolio Dual · 5M"),
        "single5":("zero","portfolio",5000000,"Portfolio Single · 5M"),
    }),
    ("fast_state_summary.csv",47657714952,{
        "baseline":("zero","portfolio",5000000,"Portfolio Single · 5M"),
        "fast":("zero","fast",5000000,"Fast State · 5M"),
        "buckets":("zero","buckets",5000000,"Lower Buckets · 5M"),
        "combined":("zero","fastbuckets",5000000,"Fast State + Buckets · 5M"),
    }),
    ("fast_lines_summary.csv",47658362741,{
        "baseline":("zero","portfolio",5000000,"Portfolio Single · 5M"),
        "lines":("zero","lines",5000000,"Fast Lines · 5M"),
        "combined":("zero","fastbuckets",5000000,"Fast State + Buckets · 5M"),
        "linescombined":("zero","fastall",5000000,"Fast State + Buckets + Lines · 5M"),
    }),
    ("grouped_open_summary.csv",47664251454,{
        "baseline":("zero","fastall",5000000,"Fast All · 5M"),
        "grouped":("zero","grouped",5000000,"Grouped OPEN · 5M"),
        "grouped8":("zero","grouped",8000000,"Grouped OPEN · 8M"),
        "baseline8":("zero","fastall",8000000,"Fast All · 8M"),
    }),
    ("hybrid_summary.csv",47656385821,{
        "single5":("zero","portfolio",5000000,"Portfolio Single · 5M"),
        "stitch5":("zero","stitch",5000000,"Portfolio + Stitch"),
        "perimeter5":("zero","perimeter",5000000,"Portfolio + Perimeter"),
        "hybrid5":("zero","hybrid",5000000,"Hybrid Single · 5M"),
        "hybriddual3":("fastdual","hybrid",3000000,"Hybrid Dual · 3M"),
    }),
)
def catalog(beam_available=True,relative_available=False):
    rows=[]
    for filename,run,modes in SOURCES:
        with (ROOT/"benchmarks"/filename).open(newline="",encoding="utf-8") as f:
            for r in csv.DictReader(f):
                profile,strategy,nodes,label=modes[r["mode"]]
                suite=r.get("suite","korf50")
                rows.append(dict(id=f"{run}-{suite}-{r['mode']}",suite=suite,run=run,label=label,profile=profile,
                    strategy=strategy,nodes=nodes,seconds=10,kind="historical",cases=int(r.get("cases",50 if suite=="korf50" else 100)),
                    solved=int(r["solved"]),exact=int(r["exact_length"]),mean=float(r["mean_error_pct"]),
                    p95=float(r["p95_error_pct"]),time=float(r["mean_seconds"]),expanded=int(float(r["mean_expanded"]))))
    # Exact measured configurations; no comparison between different budgets.
    recent=(
        ("warm2_full_5s_summary.csv",48675613849,5,{"baseline":("single20","Single20 32M","research"),"warm2":("warm2","Warm2 32M","recommended")}),
        ("warm2_full_stall_30s_summary.csv",48475357825,30,{"baseline":("single20","Single20 32M","research"),"warm2":("warm2","Warm2 32M","research")}),
        ("reclaim_full_30s_summary.csv",0,30,{"packed32m":("packed32","Packed 32M","research"),"dense32m":("dense32","Dense 32M","research"),"reclaim20":("reclaim20","Dense32M + Reclaim20","research")}),
        ("beam_learned_selection_5s_summary.csv",48780284119,5,{"warm2":("warm2","Warm2 32M","research"),"beam":("beam","Pure Beam","experimental"),"ranktie":("ranktie","Rank-Tie Beam","candidate"),"rankglobal":("rankglobal","Rank-Global Beam","experimental")}),
        ("beam_rank_v2_full_5s_summary.csv",48792494048,5,{"warm2":("warm2","Warm2 32M","research"),"ranktie":("ranktie","Rank-Tie Beam","research"),"rankv2":("rankv2","Rank v2 Beam","candidate")}),
        ("chain_interval_full_5s_summary.csv",48825799508,5,{"warm2":("warm2","Warm2 32M","research"),"rankv2":("rankv2","Rank v2 Beam","research"),"cutoff4":("cutoff4","Cutoff4 Beam","candidate")}),
        ("diverse_portfolio_full_5s_summary.csv",48917010345,5,{"warm2":("warm2","Warm2 32M","research"),"cutoff4":("cutoff4","Cutoff4 Beam","research"),"mix3":("mix3","Mix3 Beam","candidate")}),
    )
    def optional(r,*keys):
        for k in keys:
            if r.get(k) not in (None,""):return float(r[k])
        return None
    for filename,run,budget,modes in recent:
        with (ROOT/"benchmarks"/filename).open(newline="",encoding="utf-8") as f:
            for r in csv.DictReader(f):
                if run and r.get("run") and int(r["run"])!=run:continue
                if r["mode"] not in modes:continue
                strategy,label,kind=modes[r["mode"]]
                if strategy in ("beam","ranktie","rankglobal","rankv2","cutoff4","mix3") and not beam_available:continue
                suite=r["suite"];n=int(r["n"])
                rows.append(dict(id=f"{filename}-{suite}-{r['mode']}",suite=suite,run=run or None,
                    source=filename,label=label,kind=kind,profile="component",strategy=strategy,
                    nodes=0 if strategy in ("beam","ranktie","rankglobal","rankv2","cutoff4","mix3") else 32000000,seconds=budget,cases=n,
                    solved=int(r.get("solved") or n),exact=int(r["exact"]) if r.get("exact") else None,
                    mean=optional(r,"mean_error_pct"),p95=None,extra=optional(r,"mean_extra"),
                    mean_length=optional(r,"mean_length"),worst=optional(r,"worst_extra","worst"),
                    rss=optional(r,"peak_rss_mib"),time=float(r["mean_seconds"]),expanded=None))
    if relative_available:
        # Three repetitions, with exact length on every board in each run.
        for suite,n,mean_s,rss in (("deepcubea496",496,4.421931,896.696),("korf50",50,4.824606,896.864)):
            rows.append(dict(id="early33-"+suite,suite=suite,run=51230741429,label="Early 33",
                kind="candidate",profile="relative",strategy="early33",nodes=0,seconds=5,cases=n,
                solved=n,exact=n,mean=0,p95=0,extra=0,worst=0,rss=rss,time=mean_s,expanded=None,repeats=3))
    return rows

def recommend(rows,suite="korf50"):
    for r in rows:
        if r["strategy"]=="early33" and r["suite"]=="deepcubea496":return r
    preferred=next((r for r in rows if r.get("kind")=="recommended" and r["suite"]=="deepcubea496" and r["seconds"]==5 and r["solved"]==r["cases"]),None)
    if preferred:return preferred
    eligible=[r for r in rows if r["suite"]==suite and r["solved"]==r["cases"] and r["seconds"]==10]
    return min(eligible,key=lambda r:(r["mean"],r["p95"],r["time"],-r["run"]))
