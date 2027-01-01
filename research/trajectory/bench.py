"""Fixed-width comparison and independent path replay for each batch."""
from pathlib import Path
import csv
import sys
from statistics import mean

HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'survival'))
from functools import lru_cache
from probe import replay, residual
from inputs import generate
from test32 import all_inputs, random_boards
from score import sign

ARCHIVE = HERE.parents[1]/'benchmarks'/'trajectory'
SCREEN = ['base','hard3','pair','trace','strong']
MODELS = {'screen':SCREEN,'confirm':SCREEN[:-1],'residual':SCREEN[:-1],'sweep':SCREEN[2:]}
WIDTH = {'screen':2048,'confirm':2048,'residual':0,'sweep':-1}


@lru_cache(maxsize=1)
def data():
    # All evaluation inputs exclude the original 300 sources and the preceding
    # access experiments, except the two labeled residual batches.
    seen = {tuple(map(int,line.split()[2:])) for line in
            (HERE.parent/'rank'/'training.txt').read_text().splitlines()}
    for fn in (all_inputs,random_boards):
        seen.update(tuple(b) for _,_,*b in fn())
    for count,seed in ((160,2027010101),(160,2027010102),(80,2027010103)):
        seen.update(tuple(b) for _,_,*b in generate(count,seed))
    cases=list(residual())
    seen.update(tuple(tail[:-1]) for _,_,*tail in cases)
    batches={}
    for name,count,seed in [('screen',120,2027011101),('confirm',160,2027011102),('timed',80,2027011103)]:
        boards=[b for _,_,*b in generate(count,seed)]
        assert len({tuple(b) for b in boards}-seen)==count
        seen.update(tuple(b) for b in boards)
        batches[name]=boards
    batches['residual']=[b[:-1] for _,_,*b in cases]
    batches['sweep']=[b[:-1] for i,_,*b in cases if i in {20064,20227,40272,40297,40323}]
    assert len(batches['sweep'])==5
    return batches


def audit(file,boards,models,width):
    rows={}
    schedules=range(10) if width<0 else [0] if width else [0,2]
    with open(file) as stream:
        for row in csv.DictReader(stream):
            i,m,s=int(row['row']),row['model'],int(row['schedule'])
            assert 0<=i<len(boards) and (i,m,s) not in rows
            assert int(row['width'])==(width if width>0 else 8192) and int(row['expanded'])>0
            assert float(row['seconds'])>0 and 0<len(row['path'])<181
            replay(boards[i],row['path'])
            rows[i,m,s]=row
    idx=range(len(boards))
    assert set(rows)=={(i,m,s) for i in idx for m in models for s in schedules}
    lengths={}
    for m in models:
        runs=[[rows[i,m,s] for s in schedules] for i in idx]
        lengths[m]=[min(len(r['path']) for r in run) for run in runs]
        elapsed=[sum(float(r['seconds']) for r in run) for run in runs]
        print(m,'length',round(mean(lengths[m]),5),'sec',round(mean(elapsed),5),
              'expanded',sum(int(r['expanded']) for run in runs for r in run))
    for ref in ('base','hard3','pair'):
        if ref not in models:continue
        for m in models:
            if m==ref:continue
            delta=[a-b for a,b in zip(lengths[m],lengths[ref])]
            assert all(d%2==0 for d in delta)
            w,l=sum(d<0 for d in delta),sum(d>0 for d in delta)
            print(m,'vs',ref,w,delta.count(0),l,'saved',-sum(delta),'p',round(sign(w,l),6))
    return lengths


if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    batch=sys.argv[1]
    boards=data()[batch]
    width,models=WIDTH[batch],MODELS[batch]
    if len(sys.argv)==2:
        print(len(boards),width,','.join(models))
        for b in boards:print(*b)
    else:
        path=ARCHIVE/(batch+'.csv') if sys.argv[2]=='--archive' else sys.argv[2]
        lengths=audit(path,boards,models,width)
        if batch in ('residual','sweep'):
            refs={tuple(tail[:-1]):(i,u) for i,u,*tail in residual()}
            for m in models:
                print(m,'recovered',[refs[tuple(b)][0] for b,d in zip(boards,lengths[m])
                                     if d<refs[tuple(b)][1]])
