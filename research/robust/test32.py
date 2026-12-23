import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'route'))
from split import data as previous,all_inputs,random_boards,kind,seen_boards,corpus,older,fresh,random,csv,statistics,replay
from inputs import ROOT
from score import sign

def data():
    base=[(i,k,b)for i,k,*b in all_inputs() if i<=1050]
    seen=seen_boards()|{tuple(b) for i,u,*b in older()+fresh()+corpus()+list(previous())}
    new=[(40000+i,-1,*b)for i,u,*b in random_boards(202612231133,432,seen) if kind(i)=='uniform']
    assert len(new)==216 and len(base)==546
    for j in [1,2,3]:
        cases=base[:];random.Random(202612231133+j).shuffle(cases)
        for k in range(6):
            for i,u,b in cases[91*k:91*k+91]:yield 10000*j+i,-1,*b
            for _ in range(12):yield new.pop()

def cut(j):return j*103
def audit(paths):
    boards={i:b for i,u,*b in data()}
    assert len(boards)==1854
    opt={i:k for i,k,*b in all_inputs() if i<=1050}
    d={i:{}for i in boards}
    for f in paths:
        for r in csv.DictReader(open(f)):
            i,m=int(r['case']),int(r['mode'])
            assert m not in d[i] and int(r['opt'])==-1
            replay(boards[i],r['path'])
            assert int(r['lower'])<=len(r['path'])==int(r['length']) and 0<float(r['seconds'])<10
            if i<40000:assert int(r['lower'])<=opt[i%10000]<=len(r['path']) and (len(r['path'])-opt[i%10000])%2==0
            d[i][m]=r
    for i,p in d.items():assert set(p)==({32}if i<40000 else {31,32})
    for j in (1,2,3):
        for lo,hi in [(1,496),(1001,1050)]:
            g={i:d[10000*j+i][32]for i in range(lo,hi+1)}
            err={i:int(r['length'])-opt[i]for i,r in g.items()}
            times=[float(r['seconds'])for r in g.values()]
            print(j,hi,'match',list(err.values()).count(0),'extra',sum(err.values()),max(err.values()),'miss',[i for i,v in err.items()if v],'time',round(statistics.mean(times),5),max(times),'late',sum(t>5 for t in times))
    new=[p for i,p in d.items()if i>=40000]
    diff=[int(p[31]['length'])-int(p[32]['length'])for p in new]
    print('new wins ties losses saved',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),sum(diff))
    for m in (31,32):
        print(m,'mean moves',statistics.mean(int(p[m]['length']) for p in new),'max seconds',max(float(p[m]['seconds']) for p in d.values()if m in p),'peak rss',max(int(p[m]['rss_kib']) for p in d.values()if m in p)/1024)
    print("paired sign",sign(sum(x>0 for x in diff),sum(x<0 for x in diff)),"certificates",sum(p[32]['length']==p[32]['lower'] for p in new))
    print("late all",sum(float(r['seconds'])>5 for p in d.values() for r in p.values()))
    return d
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    if sys.argv[1:]==['--archive']:
        audit([ROOT/f'benchmarks/relative_robust/robust_{j}.csv' for j in range(1,5)])
    elif len(sys.argv)==1:
        for row in data():print(*row)
    elif sys.argv[1]=='--cut':print(cut(int(sys.argv[2])))
    else:
        folder=Path(sys.argv[1])
        d=audit(sorted(folder.glob('trial_*.csv')))
        for j in range(1,5):
            with open(folder/f'robust_{j}.csv','w')as f:
                w=csv.DictWriter(f,list(d[10001][32]),lineterminator='\n')
                w.writeheader();w.writerows(d[i][m]for i in sorted(d) if i//10000==j for m in sorted(d[i]))
