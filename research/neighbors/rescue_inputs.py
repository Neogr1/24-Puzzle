"""Select the gaps only AFTER completing the 30s run. Use incumbent as upper bound."""
from boards import boards,ROOT
import csv
inputs={i:(k,b) for i,k,*b in boards()}
for r in csv.DictReader(open(ROOT/'benchmarks/relative_diversity/arm_12.csv')):
    i=int(r['case'])
    k,b=inputs[i]
    if k>=0 and k<int(r['length']):print(i,r['length'],*b)
