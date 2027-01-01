"""Unseeded, single forward pass. Repeatable independent of PDB availability."""
import csv
import sys
from statistics import mean
from probe import dest, replay
from test32 import all_inputs
from inputs import generate

def cases():
    data = list(generate(160, 2027010101))
    old = {tuple(row[2:]) for row in all_inputs()}
    assert len(set(tuple(row[2:]) for row in data) - old) == 160
    for i, _, *b in data:
        yield i, 181, *b

def audit(path):
    boards = {i:b for i,_,*b in cases()}
    results = {}
    with open(path) as f:
        for row in csv.DictReader(f):
            i,m = int(row['case']),int(row['mode'])
            assert (i,m) not in results and int(row['width']) == 2048
            assert 0 < len(row['path']) < 181 and int(row['expanded']) > 0
            replay(boards[i],row['path'])
            results[i,m] = (len(row['path']),int(row['expanded']))
    assert set(results)=={(i,m) for i in boards for m in range(5)}
    for m in range(5):
        delta = [results[i,m][0]-results[i,1][0] for i in boards]
        assert all(d%2 == 0 for d in delta)
        print(m, 'mean', mean(results[i,m][0] for i in boards),
              'vs MD', sum(d<0 for d in delta), delta.count(0), sum(d>0 for d in delta),
              'expanded',sum(results[i,m][1] for i in boards))

if __name__=='__main__':
    if not __debug__: raise RuntimeError('assertions required')
    if len(sys.argv)==1:
        for row in cases():print(*row)
    else:
        audit(dest/'open_access.csv' if sys.argv[1]=='--archive' else sys.argv[1])
