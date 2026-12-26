from test9 import *
from distill import b as train
def audit(tag,name,final=False):
    boards,d=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    if final:
        for s in ('dev','dev2'):
            assert not {tuple(x)for x in source(7,s)[0].values()}.intersection(tuple(x)for x in boards.values())
        assert not set(map(tuple,train)).intersection(map(tuple,boards.values()))
    models=sorted(set(int(x['model'])for x in rows))
    assert models[0]==0 and len(models)>=2
    if final:assert len(models)==2
    for a in models:
        r=[x for x in rows if int(x['model'])==a]
        assert len(boards)==len(r) and set(boards)=={int(x['case'])for x in r}
        for x in r:
            i=int(x['case'])
            assert int(x['public'])==d[i]
            assert int(x['lower'])<=int(x['length'])==len(x['path'])
            assert 0<float(x['seconds'])<=5
            check(boards[i],x['path'],7)
    print(name,len(rows),'paths verified')
    compare(rows,final)
    return rows
if __name__=='__main__':
    data=[s.split()for s in open('strong.txt')]
    assert len(data)==len(train)
    for a,row in zip(train,data):
        assert list(map(int,row[:-1]))==a
        check(a,row[-1],7)
    print('teacher',len(train),st.mean(len(z[-1])for z in data))
    for name in ('adapt','swing','rank','trace','cascade','memory','splice','escape'):
        audit('dev2' if name in ('cascade','splice')else 'short' if name=='memory' else 'dev',name)
    combined=[]
    for tag in ('p11','p9_10','random345681'):
        xs=audit(tag,tag,True)
        assert {int(x['model']) for x in xs}=={0,63}
        if tag.startswith('p'):combined.extend(xs)
    print('combined')
    compare(combined)
    for k in [0,63]:
        xs=[r for r in combined if int(r['model'])==k]
        print(k,'total vs public',sum(int(x['length'])for x in xs),sum(int(x['public'])for x in xs),'average expansions',round(st.mean(int(x['expanded'])for x in xs)))
