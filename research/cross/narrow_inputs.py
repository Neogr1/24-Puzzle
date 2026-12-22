"""Construct a development subset from the shared four passes in the first study."""
from inputs import all_inputs,ROOT
from selection import selected
import csv
def subset():
    data={i:b for i,k,*b in all_inputs()}
    yield from selected()
    for r in csv.DictReader(open(ROOT/'benchmarks/relative_cross/run_19.csv')):
        i=int(r['case'])
        if 1001<=i<=1050 and r['opt']!=r['relative']:
            yield i,int(r['relative']),*data[i]
if __name__=='__main__':
    for row in subset():print(*row)
