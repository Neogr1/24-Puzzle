import csv
import sys
from statistics import mean
from pathlib import Path
from probe import residual, dest, replay
from inputs import generate
from confirm_access import inputs as confirmation
from open_access import cases as screen
from test32 import all_inputs,random_boards

def inputs():
    rows=[(i,u,b[:-1]) for i,u,*b in residual()]
    old={tuple(b) for fn in (screen,confirmation,all_inputs,random_boards) for _,_,*b in fn()}
    old.update(tuple(map(int,line.split()[2:])) for line in
               (dest.parents[1]/'research/rank/training.txt').read_text().splitlines())
    for i,_,*b in generate(80,2027010103):
        assert tuple(b) not in old
        rows.append((i,0,b))
    assert len(rows)==len({tuple(b) for _,_,b in rows})==116
    return rows

def audit(path,extra=False):
    boards=inputs()[:36] if extra else inputs()
    weights=(0,100 if extra else 40)
    schedules=(6,) if extra else (0,2)
    results={}
    with open(path) as f:
        for r in csv.DictReader(f):
            i,w,s = key = tuple(int(r[k]) for k in ('row','weight','schedule'))
            assert key not in results and 0<=i<len(boards)
            assert 0<len(r['path'])<181 and float(r['seconds'])>0 and int(r['expanded'])>0
            replay(boards[i][2],r['path'])
            results[key]=r
    assert set(results)=={(i,w,s) for i in range(len(boards)) for w in weights for s in schedules}
    groups=[range(36)]
    if not extra:groups.append(range(36,116))
    for group in groups:
        lengths={}
        for w in weights:
            runs=[[results[i,w,s] for s in schedules] for i in group]
            lengths[w]=[min(len(r['path']) for r in attempts) for attempts in runs]
            print(len(group),w,'mean',mean(lengths[w]),
                  'seconds',round(mean(sum(float(r['seconds']) for r in attempts) for attempts in runs),4),
                  'expansions',sum(int(r['expanded']) for attempts in runs for r in attempts))
            if not group.start:
                print('recovered', [boards[i][0] for i in group if lengths[w][i]<boards[i][1]])
        delta=[b-a for a,b in zip(lengths[0],lengths[weights[1]])]
        assert all(d%2==0 for d in delta)
        print('W/T/L',sum(d<0 for d in delta),delta.count(0),sum(d>0 for d in delta))
        for i in group:
            if boards[i][0] in (10043,10257,40424,40225):
                print(boards[i][0],boards[i][1],lengths[0][i],lengths[weights[1]][i])

if __name__=='__main__':
    if not __debug__: raise RuntimeError('assertions required')
    if len(sys.argv)==1:
        for _,_,b in inputs():print(*b)
    else:
        folder=dest if sys.argv[1]=='--archive' else Path(sys.argv[1])
        audit(folder/'unseeded.csv')
        audit(folder/'switch5.csv',extra=True)
