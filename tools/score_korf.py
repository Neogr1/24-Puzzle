#!/usr/bin/env python3
"""Evaluate actual solution quality against known optimal distances, never a search input."""
import argparse
import csv
import math
import statistics
from pathlib import Path

def load(paths):
    data = {}
    for path in paths:
        with path.open(newline="", encoding="utf-8") as f:
            for row in csv.DictReader(f):
                i = int(row["case"])
                if i in data:
                    raise ValueError(f"duplicate case {i}")
                data[i] = row
    return data

def metrics(data, expected, mean_target=5, p95_target=math.inf):
    rows = list(data.values())
    if set(data) != set(range(1, expected+1)):
        raise ValueError("incomplete corpus coverage")
    solved = [r for r in rows if r["found"] == "1"]
    for r in rows:
        opt = int(r["known_optimal"])
        if opt <= 0 or int(r["lower"]) > opt:
            raise ValueError("invalid known distance or lower bound")
        if r["found"] == "1" and int(r["length"]) < opt:
            raise ValueError("solution shorter than reference")
    errors = sorted(100*(int(r["length"])/int(r["known_optimal"])-1) for r in solved)
    avg = lambda k, sample: statistics.mean(float(r[k]) for r in sample)
    mean_error = statistics.mean(errors) if errors else math.inf
    p95 = errors[math.ceil(len(errors)*0.95)-1] if errors else math.inf
    return (
        f'{len(solved)}/{len(rows)} | {sum(int(r["length"])==int(r["known_optimal"]) for r in solved)} | '
        f'{avg("length", solved):.2f} | {mean_error:.2f}% | {p95:.2f}% | '
        f'{avg("seconds", rows):.3f} | {avg("expanded", rows):,.0f} | '
        + ("PASS" if len(solved)==expected and mean_error <= mean_target and p95 <= p95_target else "NOT MET")
    ) if solved else f'0/{len(rows)} | 0 | - | - | - | {avg("seconds",rows):.3f} | {avg("expanded",rows):,.0f} | NOT MET'

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root", type=Path)
    p.add_argument("--expected", type=int, default=50)
    a=p.parse_args()
    modes={m:load(sorted(a.root.rglob(m+"_*.csv"))) for m in ("restart","adaptive")}
    for i, r in modes["restart"].items():
        other=modes["adaptive"].get(i)
        if other is None or (r["board"],r["known_optimal"])!=(other["board"],other["known_optimal"]):
            raise ValueError("unpaired benchmark")
    print("| Mode | Solved | Exact-length paths | Mean length | Mean actual error | P95 actual error | Mean search s | Mean expansions | 5% target |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |")
    for name, data in modes.items():
        print(f"| {name} | {metrics(data,a.expected)} |")
    print("\n| Case | Optimal length | Restart | Adaptive |")
    print("| ---: | ---: | ---: | ---: |")
    for i in sorted(modes["restart"]):
        r=modes["restart"][i]; b=modes["adaptive"][i]
        print(f'| {i} | {r["known_optimal"]} | {r["length"]} | {b["length"]} |')
if __name__=="__main__":
    main()
