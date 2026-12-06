#!/usr/bin/env python3
import argparse
from pathlib import Path
from score_korf import load, metrics

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    p.add_argument("--expected",type=int,required=True)
    a=p.parse_args()
    modes=("baseline","zero","multi","zero_multi")
    ref=None
    print("| Mode | Solved | Exact-length paths | Mean length | Mean error | P95 error | Mean search s | Mean expansions | 2% / 5% goal |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for m in modes:
        data=load(sorted(f for f in a.root.rglob(m+"_*.csv") if f.stem.rsplit("_",1)[-1].isdigit()))
        pairs={i:(r["board"],r["known_optimal"]) for i,r in data.items()}
        if ref is None:ref=pairs
        elif ref!=pairs:raise ValueError("unpaired evaluation")
        print(f"| {m} | {metrics(data,a.expected,2,5)} |")
if __name__=="__main__":main()
