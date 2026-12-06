#!/usr/bin/env python3
"""Paired corpus evaluation with exact filenames and independent path replay."""
import argparse
import re
from pathlib import Path
from score_korf import load, metrics
from validate_corpora import load as load_corpus, replay

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    p.add_argument("--corpus",required=True,choices=("korf50.txt","deepcubea100.txt","deepcubea396.txt"))
    p.add_argument("--modes",nargs="+",required=True)
    a=p.parse_args()
    known=load_corpus(a.corpus)
    print("| Mode | Solved | Exact-length paths | Mean length | Mean error | P95 error | Mean search s | Mean expansions | 2% / 5% goal |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for mode in a.modes:
        rows=load(sorted(f for f in a.root.rglob("*.csv") if re.fullmatch(re.escape(mode)+r"_\d+\.csv",f.name)))
        actual={i:(int(r["known_optimal"]),tuple(map(int,r["board"].split()))) for i,r in rows.items()}
        if actual!=known:raise ValueError(f"corpus mismatch: {mode}")
        for i,r in rows.items():
            if r["found"]=="1" and (len(r["path"])!=int(r["length"]) or not replay(known[i][1],r["path"])):
                raise ValueError(f"invalid solution: {mode} {i}")
        print(f"| {mode} | {metrics(rows,len(known),2,5)} |")
if __name__=="__main__":main()
