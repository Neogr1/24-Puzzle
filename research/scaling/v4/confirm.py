from test import *
from paired import read
from reportlib import compare
def fresh(w,n,seed):
    b,d=read(w)
    ids=list(range(3,500,12))
    old={tuple(b[i])for i in range(500)if i%12<3}
    assert len(ids)==42 and not old.intersection(tuple(b[i])for i in ids)
    return [(i,d[i],b[i])for i in ids]
if sys.argv[1]=='run':
    run.generate=fresh
    run.run('confirm',42,0,lambda w:[('/tmp/mix',[1],4.70,'mix')])
for w in (6,7):
    rows=fresh(w,42,0)
    refs={i:d for i,d,b in rows}
    boards,g=audit('confirm',w)
    assert boards=={i:b for i,d,b in rows} and set(g['m1'])==set(boards)
    assert all(float(r['seconds'])<=5 and int(r['length'])>=0 for r in g['m1'].values())
    ours={i:int(r['length']) for i,r in g['m1'].items()}
    print('Public mean',st.mean(refs.values()))
    compare(refs,ours,'confirm')
    with open(f'confirm{w}.csv','w')as f:
        print('index,public,v4',file=f)
        for i in refs:print(i,refs[i],ours[i],sep=',',file=f)
    for r in csv.DictReader(open(f'compare{w}.csv')):
        i=int(r['index']);assert i not in refs
        refs[i]=int(r['public']);ours[i]=int(r['v4'])
    print(w,'combined',len(refs),'public',st.mean(refs.values()),'v4',st.mean(ours.values()))
    compare(refs,ours,'combined')
