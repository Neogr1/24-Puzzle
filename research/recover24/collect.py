from describe import *
from cases import rows,db,unseen
from paired import test
from metrics import fixed,timed,check
def inspect():
    data=db
    ids={k for k,(_,_,d) in data.items()if d}
    dev={x for x in ids if x<40000}
    hard9={10043,10257,20064,20227,40225,40272,40297,40323,40424}
    for f,rng,arms,ns in [('gaps',dev,1,10),('rest',ids-dev,1,10),('fit',dev,9,3),('test',ids-dev,3,3),('wide',ids,2,6),('cross',set(unseen()),2,3)]:
        a=read(f)
        assert len(a)==len(rng)*arms*ns and {(int(r['id']),int(r['arm']),int(r['schedule'])) for r in a}=={(i,j,k)for i in rng for j in range(arms) for k in range(ns)}
        print(f);describe(a,data)
        if f=='wide':
            for g in (dev,ids-dev,hard9):
                describe([r for r in a if int(r['id']) in g],data)
    test('wide');test('cross')
    a=read('gaps')+read('rest')
    print('all cases');gap(a,ids);print('persistent nine');gap(a,hard9)
    for i in sorted(hard9):print('case',i);gap(a,{i})
def extra():
    inputs={k:(b,p)for k,b,p in rows}
    a=[check(read(tag+'L')+read(tag+'R'),inputs) for tag in ['base','byte','add']]
    assert all(r['path'] and int(r['lower'])<=len(r['path'])and r['known']=='-1' for r in a[-1].values())
    print('inserted',max(float(r['seconds']) for r in a[-1].values()),max(int(r['rss_kib']) for r in a[-1].values()))
    for name,ids in [('all',inputs),('public',[x for x in inputs if x<1000]),('residual',[x for x in inputs if 10000<x<50000]),('fresh',[x for x in inputs if x>=50000])]:
        v=[[len(m[i]['path'])for i in ids]for m in a]
        print(name,len(ids),'means',*[round(st.mean(x),5)for x in v])
        for tag,x in zip(['base','byte'],v):
            d=[s-t for s,t in zip(x,v[2])]
            print('vs',tag,'saved',sum(d),'W/T/L',sum(u>0 for u in d),d.count(0),sum(u<0 for u in d))
if __name__=='__main__':
    if 'combine' in sys.argv:
        for key,n in [('gaps',220),('rest',140),('fit',594),('test',126),('wide',432),('cross',384)]+[(k,36)for k in ['base1','base2','byte1','byte2']]+[(t+s,40)for t in ['base','byte','add']for s in 'LR']:bind(key,n)
    inspect();fixed();timed();extra()
