"""Use a dummy revision. These inputs and artificial scalar scores never enter benchmarks."""
from holdout import generate_rounds,kind,interval,evaluate
from known import data
from pilot import check,rows,seen_boards
from collections import Counter
from contextlib import redirect_stdout
import io
dummy='0'*40
first,second=generate_rounds(dummy)
assert [first,second]==list(generate_rounds(dummy))
seen=seen_boards()|{tuple(b)for i,k,*b in rows()}
for r in [first,second]:
    assert Counter(kind(i) for i,u,*b in r)=={'uniform':500,'walk80':250,'walk300':250}
    for i,u,*b in r:
        assert sorted(b)==list(range(25)) and u==-1 and tuple(b) not in seen
        assert sum(x>y for j,y in enumerate(b) for x in b[:j]if x!=24)%2==0
        seen.add(tuple(b))
known=[list(data(dummy,j))for j in (1,2,3)]
assert all(len(k)==546 and all(u==-1 for i,u,*b in k)for k in known)
assert sorted(known[0])==sorted(known[1])==sorted(known[2])
assert len({tuple(x[0]for x in seq) for seq in known})==3
assert 0.99<interval(500,500)[0]<1
def demo():
    return {i:{m:dict(length=60,lower=40,seconds=4.8,rss_kib=900000) for m in [12,23,25,26]} for i,u,*b in first}
with redirect_stdout(io.StringIO()):
    d=demo()
    assert evaluate(d,26)
    for k,v in [('length',64),('seconds',5.001),('rss_kib',2097153)]:
        d=demo();d[1][26][k]=v
        assert not evaluate(d,26)
    d=demo()
    for i in [j for j in d if kind(j)=='uniform'][:5]:d[i][26]['length']=62
    assert evaluate(d,26)
    d[1][12]['lower']=60
    assert not evaluate(d,26)
    d=demo()
    for i in [j for j in d if kind(j)=='walk80'][:3]:d[i][26]['length']=62
    assert not evaluate(d,26)
print('Synthetic checks passed: distinct inputs, parity, counts, time, memory, mean, tail and certificates.')
from holdout import SCREENS
for revision,n in SCREENS:
    for batch in generate_rounds(revision):
        used=[tuple(b)for i,u,*b in batch if kind(i)=='uniform'][:n]
        assert len(used)==n and not set(used)&{tuple(b)for group in [first,second]for i,u,*b in group}
print('Archived uniform prefixes are excluded from new generations.')
