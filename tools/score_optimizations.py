#!/usr/bin/env python3
import argparse
from pathlib import Path
from score_korf import load, metrics

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    args=p.parse_args()
    names=("adaptive","compact","packed","big","opportunistic")
    datasets={m:load(sorted(path for path in args.root.rglob(m+"_*.csv") if path.stem.rsplit("_",1)[-1].isdigit())) for m in names}
    baseline=datasets["adaptive"]
    if set(baseline)!=set(range(1,51)):
        raise ValueError("incomplete reference cases")
    print("| Mode | Solved | Exact-length paths | Mean length | Mean actual error | P95 actual error | Mean search s | Mean expansions | 5% target |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for name,data in datasets.items():
        if set(data)!=set(baseline) or any((data[i]["board"],data[i]["known_optimal"])!=(baseline[i]["board"],baseline[i]["known_optimal"]) for i in baseline):
            raise ValueError("unpaired benchmark")
        print(f"| {name} | {metrics(data,50)} |")
if __name__=="__main__":
    main()
