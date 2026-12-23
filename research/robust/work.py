"""Score only completed improvements at each expansion budget."""
from fixed import inputs
from test32 import csv,sys,ROOT,replay
from collections import defaultdict
def main():
    if not __debug__:raise RuntimeError('assertions required')
    dest=ROOT/'benchmarks/relative_robust/fixed.csv'
    boards={i:(k,b)for i,k,b in inputs()}
    d=defaultdict(list)
    for f in sys.argv[1:] or [dest]:
        for r in csv.DictReader(open(f)):
            i,m=int(r['case'])%10000,int(r['arm'])
            r['case']=str(i)
            k,b=boards[i]
            replay(b,r['path'])
            assert len(r['path'])>=k and (len(r['path'])-k)%2==0
            d[i,m].append(r)
    assert set(d)=={(i,m)for i in boards for m in (32,33)}
    first={}
    for (i,m),g in sorted(d.items()):
        k,b=boards[i]
        assert [int(r['pass'])for r in g]==list(range(1,len(g)+1))
        n=[int(r['expanded'])for r in g]
        assert n==sorted(n) and n[-2]<4500000
        assert [len(r['path'])for r in g]==sorted((len(r['path']) for r in g),reverse=True)
        first[i,m]=next((x for x,r in zip(n,g)if len(r['path'])==k),10**10)
    for i in boards:print(i,*[first[i,m]for m in (32,33)])
    for cap in range(2000000,4500001,250000):
        print(cap,*[sum(first[i,m]<=cap for i in boards)for m in (32,33)])
    if sys.argv[1:]:
        with open(dest,'w')as f:
            w=csv.DictWriter(f,list(next(iter(d.values()))[0]),lineterminator='\n')
            w.writeheader()
            for key in sorted(d):w.writerows(d[key])
if __name__=='__main__':main()
