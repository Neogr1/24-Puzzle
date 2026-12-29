from analyze import *
def cross(d):
    g=groups(d)
    both=[{i:r for t in 'AB' for i,r in timed(v+t,d,g[t]).items()}for v in ['ref','trial']]
    bounds={i:min(len(both[0][i]['path']),len(both[1][i]['path']),d[i][1]or 181)for i in d if i>=81000}
    if 'prep' in sys.argv:
        with open('extra.in','w')as f:
            for i,n in sorted(bounds.items()):print(i,n,*d[i][0],file=f)
        return
    extra=read('extra')
    assert len(extra)==3*len(bounds) and {(int(r['id']),int(r['arm']))for r in extra}=={(i,j)for i in bounds for j in range(3)}
    best=bounds.copy()
    for r in extra:
        i=int(r['id']);p=r['path']
        if p:
            assert play(p,d[i][0])==tuple(range(25)) and len(p)<bounds[i]
            best[i]=min(best[i],len(p))
    print('shorter references',[(i,bounds[i],n) for i,n in best.items() if n<bounds[i]])
    for name in ['uniform','walk80','walk300','md90','all']:
        ids=[i for i in best if d[i][2]==name or name=='all']
        for tag,v in zip(['ref','trial'],both):
            ds=[len(v[i]['path'])-best[i] for i in ids]
            assert all(best[i]>=int(v[i]['lower']) for i in ids)
            print(name,tag,len(ids),'matched',ds.count(0),'mean excess',round(mean(ds),5),'max',max(ds),'lower bound hits',sum(best[i]==int(v[i]['lower'])for i in ids))
    for tag,v in zip(['ref','trial'],both):
        for i in range(max(int(r['began'])for r in v.values())):
            print(tag,i,'started',sum(int(r['began'])>i for r in v.values()),'improved',sum(any(u.startswith(str(100+i)+'=')for u in r['updates'].split())for r in v.values()))
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    d,_=data()
    d.update(test_set(d));cross(d)
