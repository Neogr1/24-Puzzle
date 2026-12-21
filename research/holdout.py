"""Prepare disjoint uniform boards from Actions run 49339023796."""
import csv,pathlib,sys,statistics,collections
from path_audit import walk
from check_matrix import inputs
used={b for _,b in inputs('all.in').values()}
for tag,folder in (('F','fresh_uniform100_30s'),('H','holdout_uniform100_30s')):
    data=[row for f in (pathlib.Path(sys.argv[1])/folder).glob('rev8_*.csv') for row in csv.DictReader(f.open())]
    assert len(data)==100
    for r in sorted(data,key=lambda x:int(x['case'])):
        assert r['board'] not in used
        used.add(r['board'])
        walk(r['board'],r['path'])
        assert int(r['length'])==len(r['path'])
        print(tag+r['case'],r['length'],r['board'])
