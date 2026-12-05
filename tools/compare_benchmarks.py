#!/usr/bin/env python3
"""Summarize paired benchmark CSVs on the same boards."""
import argparse
import csv
import statistics

def load(path):
    with open(path, newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))

def stats(rows):
    solved = [r for r in rows if r["found"] == "1"]
    mean = lambda key, sample: statistics.mean(float(r[key]) for r in sample)
    length = f'{mean("length", solved):.2f}' if solved else "-"
    gap = f'{100 * statistics.mean(int(r["length"])/int(r["lower"])-1 if int(r["lower"]) else 0 for r in solved):.2f}%' if solved else "-"
    return f'{len(solved)}/{len(rows)} | {sum(int(r["optimal"]) for r in rows)} | {length} | {mean("lower",rows):.2f} | {gap} | {mean("seconds",rows):.3f} | {mean("expanded",rows):,.0f}'

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("restart")
    parser.add_argument("reuse")
    args = parser.parse_args()
    baseline, reuse = load(args.restart), load(args.reuse)
    if not baseline or [(r["case"], r["board"]) for r in baseline] != [(r["case"], r["board"]) for r in reuse]:
        raise ValueError("Benchmarks must contain identical boards in identical order")
    print("| Mode | Solved | Certified optimal | Mean length (solved) | Mean LB | Mean gap upper bound (solved) | Mean search s | Mean expansions |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    print(f"| Restart | {stats(baseline)} |")
    print(f"| Reuse | {stats(reuse)} |")
    print()
    print("| Case | Restart length | Reuse length | Restart LB | Reuse LB |")
    print("| --- | ---: | ---: | ---: | ---: |")
    for a,b in zip(baseline,reuse):
        print(f'| {a["case"]} | {a["length"]} | {b["length"]} | {a["lower"]} | {b["lower"]} |')

if __name__ == "__main__":
    main()
