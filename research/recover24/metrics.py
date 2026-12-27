from describe import *
from cases import rows,db
def intervals(d):
    rng=random.Random(390123)
    n=len(d);avg=[sum(rng.choices(d,k=n))/n for _ in range(10000)]
    avg.sort();return [round(avg[i],5)for i in (249,9749)]
def check(a,items):
    b={}
    for r in a:
        k=int(r['id']);assert k not in b
        board,ref=items[k];p=r['path']
        assert (len(p)==int(r['length'])) and (not p or play(p,board)==tuple(range(25)))
        assert float(r['seconds'])>=0 and int(r['expanded'])>0
        b[k]=r
    assert b.keys()==items.keys()
    return b
def fixed():
    cases={k:(b,p)for k,(b,p,d) in db.items()if d}
    order=['base1','byte1','byte2','base2']
    a=[check(read(tag),cases)for tag in order]
    for k in cases:
        assert len({(r[k]['path'],r[k]['expanded']) for r in a})==1
    for j,r in enumerate(a):
        print(order[j],sum(int(v['expanded']) for v in r.values()),round(sum(float(v['seconds'])for v in r.values()),3),max(int(v['rss_kib'])for v in r.values()))
    first=[float(a[0][k]['seconds'])+float(a[3][k]['seconds']) for k in cases]
    other=[float(a[1][k]['seconds'])+float(a[2][k]['seconds']) for k in cases]
    gains=[math.log(x/y)for x,y in zip(first,other)]
    print('baseline/byte total',sum(first)/sum(other),'geomean',math.exp(st.mean(gains)),'CI',[math.exp(x)for x in intervals(gains)],'faster',sum(x>0 for x in gains))
def timed():
    inputs={k:(b,p)for k,b,p in rows}
    a,b=[check(read(tag+'L')+read(tag+'R'),inputs) for tag in ['base','byte']]
    for d in [a,b]:
        assert all(r['path'] and int(r['lower'])<=len(r['path'])and r['known']=='-1' for r in d.values())
        print('seconds mean max',st.mean(float(r['seconds'])for r in d.values()),max(float(r['seconds'])for r in d.values()),'max RSS',max(int(r['rss_kib'])for r in d.values()),'late',sum(float(r['seconds'])>5 for r in d.values()),'passes',sum(int(r['passes'])for r in d.values()))
    for name,ids in [('all',inputs),('public',[k for k in inputs if k<=496]),('residual32',[k for k in inputs if 10000<=k<40000]),('residual33',[k for k in inputs if 40000<=k<50000]),('fresh',[k for k in inputs if k>=50000])]:
        def lengths(d):return [len(d[k]['path']) for k in ids]
        x,y=lengths(a),lengths(b)
        diffs=[i-j for i,j in zip(x,y)]
        ratios=[math.log(int(b[k]['expanded'])/int(a[k]['expanded']))for k in ids]
        print(name,len(ids),round(st.mean(x),4),round(st.mean(y),4),'W/T/L',sum(u>0 for u in diffs),diffs.count(0),sum(u<0 for u in diffs),'saved',sum(diffs),'nodes',*[sum(int(d[k]['expanded'])for k in ids)for d in [a,b]])
        if name=='all':print('saved CI',intervals(diffs),'nodes geomean',math.exp(st.mean(ratios)),'CI',[math.exp(u)for u in intervals(ratios)])
        if name not in ('all','fresh'):
            ref=[inputs[k][1] if name=='public' else len(inputs[k][1])for k in ids]
            for l in (x,y):
                ds=[i-j for i,j in zip(l,ref)]
                if name=='public':assert min(ds)>=0
                print('<=ref',sum(x<=0 for x in ds),'excess sum max',sum(ds),max(ds))
if __name__=='__main__':
    if 'fixed' in sys.argv:fixed()
    if 'timed' in sys.argv:timed()
