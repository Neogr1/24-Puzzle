#!/usr/bin/env python3
"""Pair failure-certificate arms by preset case and table size."""
import csv, statistics, sys
from pathlib import Path
from score_long_hard import main as validate_and_score

if __name__ == '__main__':
    validate_and_score()
    root=Path(sys.argv[1]);budget=int(sys.argv[2]);ids=list(map(int,sys.argv[3].split(',')));modes=sys.argv[4].split(',')
    rows={}
    for f in root.rglob('*.csv'):
        for r in csv.DictReader(f.open()):
            rows[int(r['case']),r['mode']]=r
    print('\n| mode | mean heuristic evaluations | mean cache occupancy | mean full-node cache hits | mean outgoing-edge hits |')
    print('|---|---:|---:|---:|---:|')
    for m in modes:
        r=[rows[i,m] for i in ids]
        assert all(int(x['heuristic_evals'])>=0 for x in r)
        cap=(1<<23) if m.endswith('8m') else (1<<20)
        print(f"| {m} | {statistics.mean(int(x['heuristic_evals']) for x in r):.0f} | {statistics.mean(int(x['peak_nodes'])/cap for x in r):.2%} | {statistics.mean(int(x['full_cache_hits'] if m.startswith('edge') else x['cache_hits']) for x in r):.0f} | "+(f"{statistics.mean(int(x['cache_hits']) for x in r):.0f} |" if m.startswith('edge') else 'n/a |'))
    print('\n| paired arm | improved/tied/regressed lengths | wins/ties/losses on penalized exact time |')
    print('|---|---:|---:|')
    def et(r):
        ref=int(r['reference'])
        return next((float(t) for t,n in (x.split(':') for x in r['events'].split(';') if x) if int(n)==ref),float(budget))
    for a,b in [('edge1m','dfs'),('edge8m','dfs8m'),('dfs8m','dfs'),('edge8m','edge1m')]:
        if a not in modes or b not in modes:continue
        pairs=[(rows[i,a],rows[i,b]) for i in ids]
        diffs=[int(x['length'])-int(y['length']) for x,y in pairs]
        times=[et(x)-et(y) for x,y in pairs]
        print(f"| {a} vs {b} | {sum(d<0 for d in diffs)}/{sum(d==0 for d in diffs)}/{sum(d>0 for d in diffs)} | {sum(d<-.1 for d in times)}/{sum(abs(d)<=.1 for d in times)}/{sum(d>.1 for d in times)} |")
