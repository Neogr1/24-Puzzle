from test import *
def audit(tag,name):
    boards,d=source(7,tag)
    for s in ('dev','dev2'):
        assert not {tuple(x)for x in source(7,s)[0].values()}.intersection(tuple(x)for x in boards.values())
    rows=list(csv.DictReader(open(name+'.csv')))
    models=sorted(set(int(x['model'])for x in rows))
    assert len(models)==2 and models[0]==0
    for a in models:
        r=[x for x in rows if int(x['model'])==a]
        assert len(boards)==len(r) and set(boards)=={int(x['case'])for x in r}
        for x in r:
            i=int(x['case'])
            assert int(x['public'])==d[i]
            assert int(x['lower'])<=int(x['length'])==len(x['path'])
            assert 0<float(x['seconds'])<=5
            check(boards[i],x['path'],7)
    print(name)
    compare(rows)
    return rows
if __name__=='__main__':
    full=[]
    for tag,name in [('p11','first'),('random816401','random48'),('p9_10','second')]:
        if Path(name+'.csv').exists():
            rows=audit(tag,name)
            if tag.startswith('p'):full.extend(rows)
    if len(full)==246:
        print('combined')
        compare(full)
