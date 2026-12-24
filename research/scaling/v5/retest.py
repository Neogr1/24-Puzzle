from evaluate import *
from measure import compare
def go(folder,offset):
    if sys.argv[1]=='run':
        run.generate=fresh
        run.run(folder,42,offset,lambda w:[('/tmp/next',[1],4.7,'next')])
    out={}
    for w in (6,7):
        boards,g=audit(folder,w)
        rows=fresh(w,42,offset)
        assert {i:b for i,d,b in rows}==boards
        refs={i:d for i,d,b in rows}
        r=g['n1']
        assert set(r)==set(refs) and all(float(x['seconds'])<=5 and int(x['length'])>=0 for x in r.values())
        vals={i:int(x['length']) for i,x in r.items()}
        compare(refs,vals,folder+' vs public')
        out[w]=(refs,vals)
        with open(f'{folder}/compare{w}.csv','w')as f:
            print('index,public,student',file=f)
            for i in refs:print(i,refs[i],vals[i],sep=',',file=f)
    return out
if __name__=='__main__':
    x=go('next',6);y=go('extra',7)
    for w in (6,7):
        a,b=x[w];c,d=y[w]
        compare(a|c,b|d,str(w)+' combined')
