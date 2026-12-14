#!/usr/bin/env python3
"""Quality protocol v2: complete case coverage, replay, exact vs unknown, resource data."""
import argparse
import csv
import hashlib
import json
import math
import re
import statistics as st
from pathlib import Path
from validate_corpora import replay
import branch_metrics
from resource_metrics import time_metrics, phase_a_metrics
ROOT=Path(__file__).resolve().parents[1]/"benchmarks"
def percentile(xs,q):
    return sorted(xs)[max(0,math.ceil(len(xs)*q)-1)] if xs else None
def mean(xs):return st.mean(xs) if xs else None
def read_corpus(name):
    path=ROOT/name;cases={}
    for l in path.read_text().splitlines():
        if not l or l.startswith("#"):continue
        i,d,*b=map(int,l.split())
        if i in cases or d< -1 or sorted(b)!=list(range(25)):raise ValueError("bad reference")
        if sum(a>c for j,a in enumerate(b) if a!=24 for c in b[j+1:] if c!=24)%2:raise ValueError("invalid parity")
        cases[i]=(d,tuple(b))
    if len(set(b for _,b in cases.values()))!=len(cases):raise ValueError("duplicate board")
    return cases,hashlib.sha256(path.read_bytes()).hexdigest()
def load_rows(root,mode,cases):
    rows={}
    for f in sorted(root.glob("*.csv")):
        if not re.fullmatch(re.escape(mode)+r"_\d+\.csv",f.name):continue
        with f.open(newline="") as file:
            for r in csv.DictReader(file):
                i=int(r["case"]);d=int(r["known_optimal"]);b=tuple(map(int,r["board"].split()))
                if i in rows or cases.get(i)!=(d,b):raise ValueError(f"unexpected or duplicate case {i}")
                found=r["found"]=="1";proved=r["optimal"]=="1";length=int(r["length"]);lb=int(r["lower"])
                if lb<0 or (d>=0 and lb>d):raise ValueError("invalid bound")
                if found:
                    if len(r["path"])!=length or not replay(b,r["path"]) or lb>length or (d>=0 and length<d):raise ValueError("invalid path")
                    md=sum(abs(p//5-t//5)+abs(p%5-t%5) for p,t in enumerate(b) if t!=24)
                    if (length-md)%2:raise ValueError("invalid solution parity")
                elif length!=-1 or r["path"] or proved:raise ValueError("invalid unsolved row")
                if proved and (not found or lb!=length or (d>=0 and length!=d)):raise ValueError("invalid certificate")
                sec=float(r["seconds"])
                if not math.isfinite(sec) or sec<0:raise ValueError("invalid time")
                rows[i]=dict(found=found,proved=proved,length=length,lower=lb,seconds=sec,expanded=int(r["expanded"]),
                    distance=d,branch_profile=branch_metrics.parse(r),reclaims=int(r.get("reclaims",0)),reclaimed=int(r.get("reclaimed",0)),restarts=int(r.get("restarts",0)),epoch_restarts=int(r.get("epoch_restarts",0)),reverse_expanded=int(r.get("reverse_expanded",0)),reverse_seconds=float(r.get("reverse_seconds",0)),reverse_records=int(r.get("reverse_records",0)),meetings=int(r.get("meetings",0)),polish_expanded=int(r.get("polish_expanded",0)),polish_hits=int(r.get("polish_hits",0)),polish_improvements=int(r.get("polish_improvements",0)),polish_seconds=float(r.get("polish_seconds",0)),root_pattern_exact=int(r.get("root_pattern_exact",0)),root_pattern_gain=int(r.get("root_pattern_gain",0)),root_pattern_expanded=int(r.get("root_pattern_expanded",0)),root_pattern_hits=int(r.get("root_pattern_hits",0)),root_pattern_seconds=float(r.get("root_pattern_seconds",0)),root_pattern_groups=int(r.get("root_pattern_groups",0)),root_pattern_failure_hits=int(r.get("root_pattern_failure_hits",0)),root_pattern_live_hits=int(r.get("root_pattern_live_hits",0)),root_pattern_live_writes=int(r.get("root_pattern_live_writes",0)),root_pattern_evaluated=int(r.get("root_pattern_evaluated",0)),root_pattern_stronger=int(r.get("root_pattern_stronger",0)),root_pattern_gain_sum=int(r.get("root_pattern_gain_sum",0)))
    if set(rows)!=set(cases):raise ValueError(f"missing cases for {mode}")
    return rows
def aggregate(rows,budget):
    all_rows=list(rows.values());solved=[r for r in all_rows if r["found"]];n=len(all_rows)
    exact_refs=all(r["distance"]>=0 for r in all_rows)
    times=[r["seconds"] for r in all_rows];lengths=[r["length"] for r in solved]
    gap=[100*(r["length"]/max(1,r["lower"])-1) for r in solved if r["lower"]>0]
    out=dict(cases=n,solved=len(solved),certified=sum(r["proved"] for r in all_rows),
      mean_length=mean(lengths),mean_seconds=mean(times),p50_seconds=percentile(times,.5),p95_seconds=percentile(times,.95),
      p99_seconds=percentile(times,.99),max_seconds=max(times),over_budget=sum(x>budget+.25 for x in times),
      mean_expanded=mean([r["expanded"] for r in all_rows]),reclaims=sum(r["reclaims"] for r in all_rows),
      reclaimed=sum(r["reclaimed"] for r in all_rows),restarts=sum(r["restarts"] for r in all_rows),epoch_restarts=sum(r["epoch_restarts"] for r in all_rows),
      reverse_expanded=sum(r["reverse_expanded"] for r in all_rows),mean_reverse_seconds=mean([r["reverse_seconds"] for r in all_rows]),
      mean_reverse_records=mean([r["reverse_records"] for r in all_rows]),meetings=sum(r["meetings"] for r in all_rows),
      polish_expanded=sum(r["polish_expanded"] for r in all_rows),polish_hits=sum(r["polish_hits"] for r in all_rows),polish_improvements=sum(r["polish_improvements"] for r in all_rows),mean_polish_seconds=mean([r["polish_seconds"] for r in all_rows]),
      root_pattern_exact_groups=sum(r["root_pattern_exact"] for r in all_rows),root_pattern_total_groups=sum(r["root_pattern_groups"] for r in all_rows),root_pattern_failure_hits=sum(r["root_pattern_failure_hits"] for r in all_rows),root_pattern_live_hits=sum(r["root_pattern_live_hits"] for r in all_rows),root_pattern_live_writes=sum(r["root_pattern_live_writes"] for r in all_rows),root_pattern_evaluated=sum(r["root_pattern_evaluated"] for r in all_rows),root_pattern_stronger=sum(r["root_pattern_stronger"] for r in all_rows),root_pattern_gain_sum=sum(r["root_pattern_gain_sum"] for r in all_rows),root_pattern_mean_gain=mean([r["root_pattern_gain"] for r in all_rows]),root_pattern_expanded=sum(r["root_pattern_expanded"] for r in all_rows),root_pattern_hits=sum(r["root_pattern_hits"] for r in all_rows),root_pattern_mean_seconds=mean([r["root_pattern_seconds"] for r in all_rows]),
      mean_gap_upper_pct=mean(gap),p95_gap_upper_pct=percentile(gap,.95),max_gap_upper_pct=max(gap) if gap else None)
    out.update(time_metrics(times,budget))
    out['expanded_per_second']=sum(r['expanded'] for r in all_rows)/sum(times) if sum(times)>0 else None
    out['branching']=branch_metrics.aggregate(r['branch_profile'] for r in all_rows)
    if exact_refs:
        extra=[r["length"]-r["distance"] for r in solved]
        errs=[100*(r["length"]-r["distance"])/max(1,r["distance"]) for r in solved]
        out.update(exact_length=sum(x==0 for x in extra),exact_rate=sum(x==0 for x in extra)/n,
            mean_extra_moves=mean(extra),p95_extra_moves=percentile(extra,.95),max_extra_moves=max(extra) if extra else None,
            mean_error_pct=mean(errs),p95_error_pct=percentile(errs,.95))
        # Failed inputs invalidate the quality gate, even if the solved subset is excellent.
        complete=len(solved)==n
        out["competitive_gate"]=complete and out["exact_rate"]>=.97 and out["mean_extra_moves"]<=.08 and out["max_extra_moves"]<=4 and out["mean_seconds"]<=10
        out["final_gate"]=complete and out["exact_rate"]>=.99 and out["mean_extra_moves"]<=.02 and out["max_extra_moves"]<=2 and out["mean_seconds"]<=5
    return out
def resources(root,mode,rows):
    files=[f for f in root.glob("*.time") if re.fullmatch(re.escape(mode)+r"_\d+\.time",f.name)]
    rss=[];wall=[]
    for f in files:
        d=dict(x.split("=",1) for x in f.read_text().strip().split())
        rss.append(int(d["peak_rss_kib"]));wall.append(float(d["wall_seconds"]))
    expected={f.stem for f in root.glob('*.csv') if re.fullmatch(re.escape(mode)+r'_\d+\.csv',f.name)}
    return dict(processes=len(files),rss_complete=bool(expected) and {f.stem for f in files}==expected,max_rss_mib=max(rss)/1024 if rss else None,
      total_process_wall_s=sum(wall) if wall else None,
      process_overhead_s=max(0,sum(wall)-sum(r["seconds"] for r in rows.values())) if wall else None)
def main():
    p=argparse.ArgumentParser();p.add_argument("root",type=Path)
    p.add_argument("--corpus",required=True,choices=("korf50.txt","deepcubea496.txt","deepcubea100.txt","deepcubea396.txt","own_uniform100.txt","fresh_uniform100.txt","holdout_uniform100.txt"))
    p.add_argument("--budget",required=True,type=float);p.add_argument("--modes",required=True,nargs="+")
    p.add_argument("--json",type=Path,required=True);a=p.parse_args()
    cases,sha=read_corpus(a.corpus);result={"corpus":a.corpus,"sha256":sha,"budget_seconds":a.budget,"modes":{}}
    print(f"### {a.corpus}: {len(cases)} boards, {a.budget:g}s budget\n")
    print("| Mode | Solved | Exact length | Mean extra | Worst extra | Mean length | Mean time | P95 time | Peak RSS MiB | Gate |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for mode in a.modes:
        rows=load_rows(a.root,mode,cases);stats=aggregate(rows,a.budget);stats.update(resources(a.root,mode,rows));stats.update(phase_a_metrics(stats,a.budget))
        if all(d>=0 for d,_ in cases.values()):
            stats["strata"]={}
            for lo,hi in ((0,80),(81,90),(91,100),(101,1000)):
                part={i:r for i,r in rows.items() if lo<=r["distance"]<=hi}
                if part:stats["strata"][f"{lo}-{hi}"]=aggregate(part,a.budget)
        result["modes"][mode]=stats
        def fmt(k):return f"{stats[k]:.3f}" if stats.get(k) is not None else "-"
        exact=f'{stats["exact_length"]}/{stats["cases"]}' if "exact_length" in stats else "-"
        gate="FINAL" if stats.get("final_gate") else "COMPETITIVE" if stats.get("competitive_gate") else "NOT MET" if "competitive_gate" in stats else "unknown optima"
        print(f'| {mode} | {stats["solved"]}/{stats["cases"]} | {exact} | {fmt("mean_extra_moves")} | {fmt("max_extra_moves")} | {fmt("mean_length")} | {fmt("mean_seconds")} | {fmt("p95_seconds")} | {fmt("max_rss_mib")} | {gate} |')
    print('\n| Mode | > budget | > budget + 0.25s | Max overrun s | Expanded/s | RSS <=2GiB | Phase A intermediate | Phase A final |')
    print('| --- | ---: | ---: | ---: | ---: | --- | --- | --- |')
    for m,s in result['modes'].items():
        fmt=lambda k: '-' if s[k] is None else str(s[k]) if isinstance(s[k],bool) else f'{s[k]:.6g}'
        print('| '+m+' | '+' | '.join(fmt(k) for k in ('over_budget_strict','over_budget_250ms','max_overrun_seconds','expanded_per_second','memory_within_2gib','phase_a_intermediate_gate','phase_a_final_gate'))+' |')
    branches={m:s['branching'] for m,s in result['modes'].items()}
    if any(v is not None for v in branches.values()):print("\n"+branch_metrics.table(branches))
    a.json.write_text(json.dumps(result,indent=2,allow_nan=False)+"\n")
if __name__=="__main__":main()
