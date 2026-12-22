from pilot import rows,check,kind,ROOT,out,Path,sys,csv,statistics
from inputs import all_inputs
from sample import selected
import random
def corpus():
    cases=[(i,-1,*b)for i,k,*b in all_inputs()if i<=1050]
    cases.extend((i+2000,-1,*b)for i,u,*b in rows())
    cases.extend((i,-1,*b)for i,u,*b in selected() if i>=40000)
    assert len(cases)==1036 and len({tuple(b)for i,u,*b in cases})==1036
    random.Random(202612230041).shuffle(cases)
    return cases
def label(i):
    if i<=496:return 'public'
    if i<=1050:return 'korf'
    if i>40000:return 'selected'
    return kind(i-2000)
def summary(d):
    for p in d.values():
        assert int(p[27]['length'])<=int(p[25]['length'])
        assert float(p[27]['seconds'])>=float(p[25]['seconds'])
        assert int(p[27]['beam_e'])>=int(p[25]['beam_e'])
    opt={i:k for i,k,*_ in all_inputs()if i<=1050}
    for name in ('public','korf','uniform','walk80','walk300','selected'):
        ix=sorted(i for i in d if label(i)==name)
        print(name,len(ix))
        for m in (25,27):
            ts=[float(d[i][m]['seconds'])for i in ix]
            print(m,'sec',round(statistics.mean(ts),4),max(ts),'late',sum(x>(5 if m==25 else 10) for x in ts))
            if ix[0] in opt:
                err=[int(d[i][m]['length'])-opt[i] for i in ix]
                assert min(err)>=0 and all(x%2==0 for x in err)
                assert all(int(d[i][m]['lower'])<=opt[i]for i in ix)
                print('match',err.count(0),'extra',sum(err),max(err),'miss',[i for i,e in zip(ix,err)if e])
        diff=[int(d[i][25]['length'])-int(d[i][27]['length'])for i in ix]
        print('W/T/L',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),'saved',sum(diff))
if __name__=='__main__':
    if len(sys.argv)==1:
        for r in corpus():print(*r)
    else:
        path=Path(sys.argv[1])
        d=check(sorted(path.glob('trial_*.csv')),{i:b for i,u,*b in corpus()},[25,27],walk_ids=False)
        for m in (25,27):
            with open(path/f'staged_{m}.csv','w')as f:
                w=csv.DictWriter(f,list(d[1][m]),lineterminator='\n')
                w.writeheader();w.writerows(d[i][m] for i in sorted(d))
        summary(d)
