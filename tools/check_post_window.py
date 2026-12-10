#!/usr/bin/env python3
"""Check fixed-phase expansion accounting; require exercised warm windows."""
import csv,sys
from pathlib import Path
root=Path(sys.argv[1])
for suite,n in [('korf50',50),('stress30',30)]:
    for mode in (sys.argv[2:] or ('baseline','warm2','warm5','warm10')):
        rows=[]
        for p in sorted((root/suite).glob(mode+'_*.csv')):
            with p.open() as f:rows.extend(csv.DictReader(f))
        if len(rows)!=n or len({r['case'] for r in rows})!=n:raise ValueError('coverage')
        intervals=expanded=0
        for r in rows:
            i=int(r['post_fixed_intervals']);e=int(r['post_fixed_expanded'])
            if not (0<=e<=int(r['branch_post_expanded']) and i>=0 and (i or not e)):raise ValueError('fixed accounting')
            if mode=='baseline' and (i or e):raise ValueError('baseline fixed')
            intervals+=i;expanded+=e
        if mode!='baseline' and not(intervals and expanded):raise ValueError('warm phase not exercised')
        print(suite,mode,intervals,expanded)
