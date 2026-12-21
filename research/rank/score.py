"""Validate the 5s triplets independently and recompute all metrics from raw rows."""
from pathlib import Path
import sys,csv,collections,statistics
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from full.score import replay,sign
def inspect(src,folder,out):
    cases={}
    for l in open(src):
        if not l.strip() or l.startswith('#'):continue
        i,k,*b=map(int,l.split())
        assert k>=0 and i not in cases
        cases[i]=k,b
    assert len(cases)==496
    groups=collections.defaultdict(dict)
    for path in sorted(folder.glob('rank_*.csv')):
        for r in csv.DictReader(open(path)):
            i=int(r['case']);arm=int(r['mode'])
            assert arm in (0,8,9) and arm not in groups[i]
            opt,board=cases[i]
            assert int(r['opt'])==opt
            size=int(r['length'])
            assert len(r['path'])==size and int(r['lower'])<=opt<=size<=int(r['beam']) and (size-opt)%2==0
            if arm:assert size<=int(r['relative'])<=int(r['beam'])
            assert 0<float(r['seconds'])<10
            replay(board,r['path'])
            groups[i][arm]=r
    assert groups.keys()==cases.keys() and all(set(g)=={0,8,9} for g in groups.values())
    with open(out,'w') as f:
        w=csv.DictWriter(f,list(groups[1][0]),lineterminator='\n')
        w.writeheader()
        for i,g in sorted(groups.items()):w.writerows(g[j] for j in (0,8,9))
    for arm in [0,8,9]:
        rows=[g[arm] for g in groups.values()]
        errors=[int(r['length'])-int(r['opt']) for r in rows]
        ts=[float(r['seconds']) for r in rows]
        print('arm',arm,'errors',dict(collections.Counter(errors)),'mean_extra',round(statistics.mean(errors),6),'worst',max(errors),'mean_s',round(statistics.mean(ts),4),'max_s',max(ts),'late',sum(t>5 for t in ts),'rss_kib',max(int(r['rss_kib']) for r in rows))
    for a,b in ((0,8),(0,9),(8,9)):
        delta=[int(g[a]['length'])-int(g[b]['length']) for g in groups.values()]
        w=sum(x>0 for x in delta);l=sum(x<0 for x in delta)
        print(a,'->',b,w,delta.count(0),l,'saved',sum(delta),'sign p',sign(w,l))
if __name__=='__main__':inspect(sys.argv[1],Path(sys.argv[2]),sys.argv[3])
