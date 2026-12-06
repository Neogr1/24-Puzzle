#!/usr/bin/env python3
import argparse
import re
from pathlib import Path
from score_korf import load, metrics
from validate_corpora import load as load_corpus

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    p.add_argument("--expected",type=int,choices=(100,396,496))
    a=p.parse_args()
    modes=("baseline","zero","multi","zero_multi")
    ref=None
    print("| Mode | Solved | Exact-length paths | Mean length | Mean error | P95 error | Mean search s | Mean expansions | 2% / 5% goal |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for m in modes:
        data=load(sorted(f for f in a.root.rglob(m+"_*.csv") if re.fullmatch(re.escape(m)+r"_\d+\.csv", f.name)))
        pairs={i:(r["board"],r["known_optimal"]) for i,r in data.items()}
        if ref is None:
            ref=pairs
            expected=a.expected or len(ref)
            if expected not in (100,396,496):raise ValueError("invalid corpus size")
            known=load_corpus(f"deepcubea{expected}.txt")
            if {i:(int(d),tuple(map(int,b.split()))) for i,(b,d) in ref.items()}!=known:
                raise ValueError("reference corpus mismatch")
        elif ref!=pairs:raise ValueError("unpaired evaluation")
        print(f"| {m} | {metrics(data,expected,2,5)} |")
if __name__=="__main__":main()
