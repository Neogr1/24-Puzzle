#!/usr/bin/env python3
import argparse
import re
from pathlib import Path
from score_korf import load, metrics

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    a=p.parse_args()
    modes=("baseline","zero","multi","zero_multi")
    data={m:load(sorted(f for f in a.root.rglob(m+"_*.csv") if re.fullmatch(re.escape(m)+r"_\d+\.csv", f.name))) for m in modes}
    ref=data["baseline"]
    if set(ref)!=set(range(1,51)):raise ValueError("incomplete Korf50 baseline")
    print("| Mode | Solved | Exact-length paths | Mean length | Mean error | P95 error | Mean search s | Mean expansions | 2% / 5% goal |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for m,rows in data.items():
        if set(rows)!=set(ref) or any((rows[i]["board"],rows[i]["known_optimal"])!=(ref[i]["board"],ref[i]["known_optimal"]) for i in ref):raise ValueError("unpaired benchmark")
        print(f"| {m} | {metrics(rows,50,2,5)} |")
    print("\n| Case | Optimum | Baseline | Zero-aware | Multi | Zero + multi |")
    print("| ---: | ---: | ---: | ---: | ---: | ---: |")
    for i in sorted(ref):
        print(f'| {i} | {ref[i]["known_optimal"]} | '+ " | ".join(data[m][i]["length"] for m in modes)+" |")
if __name__=="__main__":main()
