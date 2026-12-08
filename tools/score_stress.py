#!/usr/bin/env python3
"""Paired uniform stress set; no optimal lengths are assumed."""
import argparse
import csv
import math
import re
import statistics
from pathlib import Path
from validate_corpora import replay
import branch_metrics

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    p.add_argument("--count",type=int,default=30)
    p.add_argument("--modes",nargs="+",required=True)
    args=p.parse_args()
    datasets={}
    reference=None
    for mode in args.modes:
        rows={}
        for f in sorted(args.root.rglob("*.csv")):
            if not re.fullmatch(re.escape(mode)+r"_\d+\.csv",f.name):continue
            for r in csv.DictReader(f.open(newline="")):
                i=int(r["case"])
                if i in rows:raise ValueError("duplicate case")
                b=tuple(map(int,r["board"].split()))
                if sorted(b)!=list(range(25)) or int(r["known_optimal"])!=-1:raise ValueError("bad stress input")
                if sum(a>c for j,a in enumerate(b) if a!=24 for c in b[j+1:] if c!=24)%2:raise ValueError("unsolvable board")
                if r["found"]=="1":
                    if len(r["path"])!=int(r["length"]) or not replay(b,r["path"]) or int(r["lower"])>int(r["length"]):
                        raise ValueError("invalid solution")
                rows[i]=r
        if set(rows)!=set(range(args.count)):raise ValueError("missing case")
        boards={i:r["board"] for i,r in rows.items()}
        if reference is None:reference=boards
        elif boards!=reference:raise ValueError("unpaired boards")
        datasets[mode]=rows
    best={i:min((int(rows[i]["length"]) for rows in datasets.values() if rows[i]["found"]=="1"),default=None) for i in reference}
    for i in reference:
        if best[i] is not None:
            for rows in datasets.values():
                r=rows[i]
                if int(r["lower"])>best[i] or (r["optimal"]=="1" and (r["found"]!="1" or int(r["length"])!=best[i])):
                    raise ValueError("inconsistent lower bound / certificate")
    def p95(xs):return sorted(xs)[math.ceil(.95*len(xs))-1]
    print("| Mode | Solved | Mean length | Mean excess vs best observed | P95 excess vs best observed | Mean certified gap upper bound | Max gap upper bound | Mean time s |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for mode,rows in datasets.items():
        solved=[r for r in rows.values() if r["found"]=="1"]
        time=statistics.mean(float(r["seconds"]) for r in rows.values())
        if not solved:
            print(f"| {mode} | 0/{args.count} | - | - | - | - | - | {time:.3f} |");continue
        excess=[100*(int(r["length"])/best[int(r["case"])]-1) for r in solved]
        gaps=[100*(int(r["length"])/max(1,int(r["lower"]))-1) for r in solved]
        print(f"| {mode} | {len(solved)}/{args.count} | {statistics.mean(int(r['length']) for r in solved):.2f} | {statistics.mean(excess):.2f}% | {p95(excess):.2f}% | {statistics.mean(gaps):.2f}% | {max(gaps):.2f}% | {time:.3f} |")
    branches={m:branch_metrics.aggregate(branch_metrics.parse(r) for r in rows.values()) for m,rows in datasets.items()}
    if any(v is not None for v in branches.values()):print("\n"+branch_metrics.table(branches))
    print("\nBest observed is a feasible upper bound, not the optimum. Certified gap is an upper bound on actual error; no optimality percentage target is inferred from this set.")
if __name__=="__main__":main()
