import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'taper'))
from new80 import fresh
from reserve import corpus as older
from measure import sys,csv,Path,statistics
from compare import corpus as previous,label,check
from pilot import rows as random_boards,seen_boards,kind
import random
def corpus():
    inputs=previous()
    taken=seen_boards()|{tuple(b) for i,u,*b in older()+fresh()}
    inputs.extend((5000+i,u,*b)for i,u,*b in random_boards(202612231113,480,taken) if kind(i)=='uniform')
    assert len(inputs)==1276 and len({tuple(b)for i,u,*b in inputs})==1276
    random.Random(202612231114).shuffle(inputs)
    return inputs
from inputs import all_inputs
def summary(d):
    opt={i:k for i,k,*_ in all_inputs()if i<=1050}
    for name in ('public','korf','uniform','walk80','walk300','selected','fresh'):
        ix=sorted(i for i in d if ('fresh' if 5000<i<6000 else label(i))==name)
        print(name,len(ix))
        for m in (29,30):
            ts=[float(d[i][m]['seconds'])for i in ix]
            print(m,'sec',round(statistics.mean(ts),4),max(ts),'late',sum(x>5 for x in ts))
            if ix[0] in opt:
                err=[int(d[i][m]['length'])-opt[i] for i in ix]
                assert min(err)>=0 and all(x%2==0 for x in err)
                assert all(int(d[i][m]['lower'])<=opt[i]for i in ix)
                print('match',err.count(0),'extra',sum(err),max(err),'miss',[i for i,e in zip(ix,err)if e])
        diff=[int(d[i][29]['length'])-int(d[i][30]['length'])for i in ix]
        print('W/T/L',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),'saved',sum(diff))
if __name__=='__main__':
    if len(sys.argv)==1:
        for r in corpus():print(*r)
    else:
        path=Path(sys.argv[1])
        d=check(sorted(path.glob('trial_*.csv')),{i:b for i,u,*b in corpus()},[29,30],walk_ids=False)
        for m in (29,30):
            with open(path/f'route_{m}.csv','w')as f:
                w=csv.DictWriter(f,list(d[1][m]),lineterminator='\n')
                w.writeheader();w.writerows(d[i][m] for i in sorted(d))
        summary(d)
