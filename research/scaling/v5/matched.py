from evaluate import *
from measure import compare
def previous(w,n,seed):return fresh(w,n,4)
if sys.argv[1]=='run':
    run.generate=previous
    run.run('matched',42,4,lambda w:[('/tmp/next',[1],4.7,'next')])
for w in (6,7):
    boards,g=audit('matched',w); old,h=audit('test',w)
    assert old==boards and set(boards)==set(g['n1'])
    assert all(float(r['seconds'])<=5 and int(r['length'])>=0 for r in g['n1'].values())
    a={i:int(x['length'])for i,x in h['s1'].items()}
    b={i:int(x['length'])for i,x in g['n1'].items()}
    compare(a,b,'vs v5')
    compare({i:d for i,d,_ in fresh(w,42,4)},b,'vs public')
