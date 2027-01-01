"""After the 160-board screen, freeze weight 100 and include a wider control."""
import csv
import sys
from math import comb
from statistics import mean, median
from open_access import cases, dest, generate, replay
from test32 import all_inputs, random_boards
from probe import residual

def inputs():
    seen = {tuple(b) for source in (all_inputs(),random_boards(),cases())
            for _,_,*b in source}
    seen.update(tuple(b[:-1]) for _,_,*b in residual())
    seen.update(tuple(map(int, line.split()[2:])) for line in
                (dest.parents[1]/'research/rank/training.txt').read_text().splitlines())
    for i,_,*b in generate(160,2027010102):
        assert tuple(b) not in seen
        seen.add(tuple(b))
        yield i,181,*b

def audit(path):
    boards = {i:b for i,_,*b in inputs()}
    rows = {}
    with open(path) as stream:
        for row in csv.DictReader(stream):
            i,m = int(row['case']),int(row['mode'])
            assert (i,m) not in rows and int(row['width'])==(4096 if m==3 else 2048)
            assert 0<len(row['path'])<181 and int(row['expanded'])>0 and float(row['seconds'])>0
            replay(boards[i],row['path'])
            rows[i,m] = row
    assert len(boards)==160 and set(rows)=={(i,m) for i in boards for m in range(4)}
    for m in range(4):
        delta = [len(rows[i,2]['path'])-len(rows[i,m]['path']) for i in boards]
        assert all(d%2==0 for d in delta)
        win,loss = sum(d<0 for d in delta),sum(d>0 for d in delta)
        n = win+loss
        p = min(1,2*sum(comb(n,k) for k in range(min(win,loss)+1))/2**n)
        times = [float(rows[i,m]['seconds']) for i in boards]
        print(m,'mean length',mean(len(rows[i,m]['path']) for i in boards),
              'total expansions',sum(int(rows[i,m]['expanded']) for i in boards),
              'seconds mean/median',round(mean(times),4),round(median(times),4),
              'access W/T/L',win,len(delta)-n,loss,'sign p',round(p,6))

if __name__=='__main__':
    if not __debug__: raise RuntimeError('assertions required')
    if len(sys.argv)==1:
        for row in inputs():print(*row)
    else:
        audit(dest/'confirm_access.csv' if sys.argv[1]=='--archive' else sys.argv[1])
