from dev import run,sys,csv,audit,st
from paired import read
from pathlib import Path
def sample(w,n,seed):
    b,d=read(w)
    old={tuple(map(int,r['board'].split()))for folder in ['../v2/external','../v3/paired'] for r in csv.DictReader(open(f'{folder}/input{w}.csv'))}
    assert len(old)==84
    ids=list(range(2,500,12))
    assert len(ids)==42 and not old.intersection(tuple(b[i])for i in ids)
    return [(i,d[i],b[i]) for i in ids]
if __name__=='__main__':
    name=sys.argv[1]
    run.generate=sample
    run.run('test',42,0,lambda w:[('/tmp/'+name,[1 if name in ('base','mix') else 0],4.70,name)])
