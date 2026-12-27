from cases import db,rows
from describe import *
from metrics import check,intervals
def newboards():
    seen={b for i,b,d in rows}|{b for b,p,d in db.values()}
    rng=random.Random(741186331)
    result={}
    while len(result)<96:
        b=list(range(25));rng.shuffle(b)
        if sum(x>y for j,x in enumerate(b) if x<24 for y in b[j+1:])%2 or tuple(b) in seen:continue
        seen.add(tuple(b));result[60001+len(result)]=(tuple(b),-1)
    return result
def audit():
    b=newboards()
    a,c=[check(read(t+'X')+read(t+'Y'),b) for t in ('base','add')]
    for d in [a,c]:
        assert all(r['path'] and int(r['lower'])<=len(r['path'])and r['known']=='-1' for r in d.values())
        print('mean',st.mean(len(r['path'])for r in d.values()),'late',sum(float(r['seconds'])>5 for r in d.values()),'peak s/RSS',max(float(r['seconds'])for r in d.values()),max(int(r['rss_kib'])for r in d.values()),'nodes',sum(int(r['expanded'])for r in d.values()))
    ds=[len(a[i]['path'])-len(c[i]['path']) for i in b]
    print('W/T/L',sum(x>0 for x in ds),ds.count(0),sum(x<0 for x in ds),'saved',sum(ds),'CI',intervals(ds))
    print('differences',[(i,len(a[i]['path']),len(c[i]['path']))for i in b if len(a[i]['path'])!=len(c[i]['path'])])
if __name__=='__main__':
    if len(sys.argv)>1:
        if 'combine' in sys.argv:
            for t in ['baseX','baseY','addX','addY']:bind(t,48)
        audit()
    else:
        b=newboards()
        for j,name in enumerate(['X','Y']):
            with open(name+'.in','w')as f:
                for i in list(b)[j*48:j*48+48]:print(i,-1,*b[i][0],file=f)
