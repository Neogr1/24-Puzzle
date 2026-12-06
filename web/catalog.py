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
def catalog():
    rows=[]
    for filename,run,modes in SOURCES:
        with (ROOT/"benchmarks"/filename).open(newline="",encoding="utf-8") as f:
            for r in csv.DictReader(f):
                profile,strategy,nodes,label=modes[r["mode"]]
                suite=r.get("suite","korf50")
                rows.append(dict(id=f"{run}-{suite}-{r['mode']}",suite=suite,run=run,label=label,profile=profile,
                    strategy=strategy,nodes=nodes,seconds=10,cases=int(r.get("cases",50 if suite=="korf50" else 100)),
                    solved=int(r["solved"]),exact=int(r["exact_length"]),mean=float(r["mean_error_pct"]),
                    p95=float(r["p95_error_pct"]),time=float(r["mean_seconds"]),expanded=int(float(r["mean_expanded"]))))
    return rows

def recommend(rows,suite="korf50"):
    eligible=[r for r in rows if r["suite"]==suite and r["solved"]==r["cases"] and r["seconds"]==10]
    return min(eligible,key=lambda r:(r["mean"],r["p95"],r["time"],-r["run"]))
