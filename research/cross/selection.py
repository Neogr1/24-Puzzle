"""Recreate only the calibration inputs from the earlier model's first four passes."""
from inputs import all_inputs,ROOT
import csv
def selected():
    data={i:b for i,k,*b in all_inputs()}
    for r in csv.DictReader(open(ROOT/'benchmarks/relative_diversity/edge_19.csv')):
        if int(r['case'])<=496 and r['opt']!=r['relative']:
            i=int(r['case'])
            yield i,int(r['relative']),*data[i]
if __name__=='__main__':
    for row in selected():print(*row)
