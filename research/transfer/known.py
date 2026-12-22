"""Check three separately timed full-reference runs. No reference length is given to C++."""
from pilot import Path,sys,check
from inputs import all_inputs
import random
targets={i:(k,b)for i,k,*b in all_inputs()if i<=1050}
assert len(targets)==546
def data(revision,j):
    assert j in (1,2,3) and len(revision) in (40,64)
    order=list(targets)
    random.Random(int(revision,16)+j).shuffle(order)
    for i in order:yield i,-1,*targets[i][1]
def gate(revision,m,root):
    ok=True
    for j in (1,2,3):
        folder=root/str(j)
        assert (folder/'revision.txt').read_text().strip()==revision
        d=check(sorted(folder.glob('trial_*.csv')),{i:b for i,u,*b in data(revision,j)},[m],walk_ids=False)
        for name,lo,hi in [('public',1,496),('Korf',1001,1050)]:
            ix=range(lo,hi+1)
            err={i:int(d[i][m]['length'])-targets[i][0] for i in ix}
            assert all(e>=0 and e%2==0 for e in err.values())
            assert all(int(d[i][m]['lower'])<=targets[i][0]for i in ix)
            late=[i for i in ix if float(d[i][m]['seconds'])>5]
            bad_rss=[i for i in ix if not 0<int(d[i][m]['rss_kib'])<=2*1024*1024]
            missed=[i for i,v in err.items()if v]
            result=not late and not bad_rss and len(missed)<=int(name=='Korf') and max(err.values())<=2
            ok &= result
            print(j,name,'missed',missed,'max extra',max(err.values()),'late',late,'rss violations',bad_rss,'pass',result)
    return ok
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Do not disable assertions')
    if len(sys.argv)==3:
        for r in data(sys.argv[1],int(sys.argv[2])):print(*r)
    elif len(sys.argv)==4:sys.exit(0 if gate(sys.argv[1],int(sys.argv[2]),Path(sys.argv[3]))else 1)
    else:raise SystemExit('known.py REVISION ROUND or known.py REVISION MODE ROOT')
