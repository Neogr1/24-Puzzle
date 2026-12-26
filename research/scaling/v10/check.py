from bench10 import *
def md(b):return sum(abs(i%7-v%7)+abs(i//7-v//7)for i,v in enumerate(b)if v!=48)
def verify(tag,name,details=False):
    b,d=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    ids=sorted(set(int(x['model'])for x in rows))
    for model in ids:
        r=[x for x in rows if int(x['model'])==model]
        assert len(r)==len(b) and {int(x['case']) for x in r}==set(b)
        for x in r:
            i=int(x['case'])
            assert d[i]==int(x['public']) and int(x['lower'])<=int(x['length'])==len(x['path'])
            assert 0<float(x['seconds'])<5
            check(b[i],x['path'],7)
    print(name,len(rows),'valid',flush=True)
    compare(rows,details)
    return rows
if __name__=='__main__':
    for tag,names in [('dev',['wall','dual','diverse']),('dev2',['race']),('short',['rush'])]:
        for name in names:
            verify(tag,name)
