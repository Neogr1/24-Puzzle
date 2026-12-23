from test32 import ROOT,sys,Path,csv,random,random_boards,all_inputs,statistics
from pilot import check
from holdout import evaluate
def cut(j):return 2118*j//18
def data():
    base=[(i,b)for i,k,*b in all_inputs()if i<=1050]
    pilot=list(random_boards())
    for j in range(1,4):
        rng=random.Random(202612231143+j)
        group=[(10000*j+i,-1,*b)for i,b in base]
        group.extend((40000+i,-1,*b)for i,u,*b in pilot[(j-1)*160:j*160])
        assert len(group)==706
        rng.shuffle(group)
        yield from group
def audit(paths):
    opt={i:k for i,k,*_ in all_inputs() if i<=1050}
    boards={i:b for i,u,*b in data()}
    assert len(boards)==2118
    d=check(paths,boards,[33],walk_ids=False)
    for j in [1,2,3]:
        for lo,hi in [(1,496),(1001,1050)]:
            g={i:d[j*10000+i][33]for i in range(lo,hi+1)}
            e={i:int(r['length'])-opt[i]for i,r in g.items()}
            assert all(int(g[i]['lower'])<=opt[i] and v>=0 and v%2==0 for i,v in e.items())
            t=[float(r['seconds'])for r in g.values()]
            print(j,hi,'match',list(e.values()).count(0),'miss',[(i,v)for i,v in e.items() if v],'seconds',round(statistics.mean(t),5),max(t))
    print('late',sum(float(p[33]['seconds'])>5 for p in d.values()),'peak MiB',max(int(p[33]['rss_kib'])for p in d.values())/1024)
    pilot=check([ROOT/f'benchmarks/relative_transfer/pilot_{m}.csv'for m in (12,23,25)],{i:b for i,u,*b in random_boards()},[12,23,25])
    for i,p in pilot.items():p[33]=d[i+40000][33]
    evaluate(pilot,33)
    return d
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    if len(sys.argv)==1:
        for row in data():print(*row)
    elif sys.argv[1]=='--cut':print(cut(int(sys.argv[2])))
    elif sys.argv[1]=='--archive':audit([ROOT/f'benchmarks/relative_robust/early_{j}.csv'for j in range(1,5)])
    else:
        folder=Path(sys.argv[1])
        d=audit(sorted(folder.glob('trial_*.csv')))
        for j in range(1,5):
            with open(folder/f'early_{j}.csv','w')as f:
                w=csv.DictWriter(f,list(d[10001][33]),lineterminator='\n')
                w.writeheader();w.writerows(d[i][33]for i in sorted(d) if i//10000==j)
