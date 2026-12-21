"""Merge shards without silently losing failures, duplicates or partial runs."""
import csv,sys,pathlib,glob
out=pathlib.Path(sys.argv[1])
for prefix,target,expected in [('base','pilot_base',60),('mix','pilot_new',60),('short','quick_base',84),('shortnew','quick_new',84),('cached','quick_cached',84)]:
    fs=sorted(glob.glob(prefix+'_*.csv'))
    if len(fs)!=7:raise ValueError(prefix)
    rows=[]
    for file in fs:
        with open(file) as f:
            r=csv.DictReader(f)
            rows.extend(r)
            header=r.fieldnames
    if len(rows)!=expected or len({r['case'] for r in rows})!=expected:raise ValueError(target)
    with (out/(target+'.csv')).open('w') as f:
        w=csv.DictWriter(f,header,lineterminator='\n');w.writeheader()
        w.writerows(sorted(rows,key=lambda r:int(r['case'])))
