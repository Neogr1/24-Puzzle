#!/usr/bin/env python3
"""Retry only previously timed-out same-h probes, keeping original split and IDs."""
import csv,sys
from pathlib import Path
old,out=map(Path,sys.argv[1:3])
out.mkdir(parents=True,exist_ok=True)
for split,n in [('train',200),('validation',54)]:
    plan={int(l.split()[0]):l for l in (old/'plan'/f'{split}.txt').read_text().splitlines()}
    with (old/'raw'/f'{split}.csv').open(newline='') as f:
        rows=list(csv.DictReader(f))
    assert len(rows)==len(plan) and {int(r['case']) for r in rows}==plan.keys()
    ids=[int(r['case']) for r in rows if r['status']=='timeout']
    assert len(ids)==n and all(int(r['distance'])==-1 and int(r['good_h'])==int(r['child_h']) for r in rows if r['status']=='timeout')
    (out/f'{split}.txt').write_text(''.join(plan[i]+'\n' for i in ids))
    print(split,len(ids))
