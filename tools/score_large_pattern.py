#!/usr/bin/env python3
"""Report lower-bound gains separately from probe cost."""
import csv
import statistics as st
import sys
from pathlib import Path
for path in map(Path,sys.argv[1:]):
    with path.open(newline="") as f: rows=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(f)]
    assert rows and len({r["case"] for r in rows})==len(rows)
    print(f"### {path.stem}: {len(rows)} inputs")
    print("| Depth | Mean bound | Improved | Mean gain | Max gain | Mean lookups | Mean us |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for depth in range(1,4):
        k=f"probe{depth}";gains=[r[k]-r["fixed"] for r in rows]
        assert all(g>=0 for g in gains)
        assert all(r["known_optimal"]<0 or r[k]<=r["known_optimal"] for r in rows)
        print(f'| {depth} | {st.mean(r[k] for r in rows):.3f} | {sum(g>0 for g in gains)}/{len(rows)} | {st.mean(gains):.3f} | {max(gains):.0f} | {st.mean(r[f"lookups{depth}"] for r in rows):.1f} | {st.mean(r[f"us{depth}"] for r in rows):.2f} |')
    print()
