from check import *
def phases(rows,tag):
    b,d=source(7,tag)
    for m in sorted(set(int(x['model'])for x in rows)):
        r=[x for x in rows if int(x['model'])==m]
        print('model',m,'mean expanded',round(st.mean(int(x['expanded'])for x in r)))
        for hi in (False,True):
            z=[x for x in r if (md(b[int(x['case'])])>=200)==hi]
            if not z:continue
            print('MD>=200' if hi else 'MD<200',len(z))
            for key in ('first','four','block','ninety','pre','length'):
                diff=[int(x[key])-int(x['public'])for x in z if int(x[key])]
                if diff:print(key,len(diff),'mean gap',round(st.mean(diff),3))
def full(tag):
    b,d=source(7,tag)
    excluded=set(tuple(map(int,line.split()[:-1]))for line in open('../v9/strong.txt'))
    for t in ('dev','dev2','p4_6'):
        excluded.update(map(tuple,source(7,t)[0].values()))
    assert not excluded.intersection(map(tuple,b.values()))
    rows=verify(tag,tag,True)
    if tag[0]=='p':
        phases(rows,tag)
        for h in (False,True):
            sub=[r for r in rows if (md(b[int(r['case'])])>=200)==h]
            if sub:compare(sub,True)
    return rows
if __name__=='__main__':
    for t in sys.argv[1:]:full(t)
