#!/usr/bin/env python3
import csv
import statistics as st
from pathlib import Path
import sys
for p in map(Path,sys.argv[1:]):
    with p.open(newline="") as f:rows=[{k:int(v) for k,v in r.items()} for r in csv.DictReader(f)]
    assert rows and len({r["case"] for r in rows})==len(rows)
    print(f"### {p.stem}: {len(rows)} boards")
    print("| Distance | Mean | Improved vs LC | Improved vs current PDB | Max gain vs PDB |")
    print("| --- | ---: | ---: | ---: | ---: |")
    for k in ("md","inversion","lc","inv_lc","walking","walking_lc_inv","pdb","combined"):
        if rows[0][k]<0:continue
        assert all(r[k]>=0 and (r["known_optimal"]<0 or r[k]<=r["known_optimal"]) for r in rows)
        print(f"| {k} | {st.mean(r[k] for r in rows):.3f} | {sum(r[k]>r['lc'] for r in rows)} | {sum(r[k]>r['pdb'] for r in rows)} | {max(r[k]-r['pdb'] for r in rows)} |")
    print()
