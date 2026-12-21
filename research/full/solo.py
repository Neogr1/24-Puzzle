"""Standalone 5s replication with no matched control."""
import sys
from analyze import readpublic,load,report,DIR,ROOT,dump
cases=readpublic(ROOT/'benchmarks/deepcubea496.txt')
paths=sys.argv[1:] or [DIR/'solo.csv']
d=load(paths,cases,[9])
if sys.argv[1:]:dump([p[9] for p in d.values()],DIR/'solo.csv')
report(d,[9],5,True)
