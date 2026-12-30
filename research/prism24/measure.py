"""Replay every successful path. Combine worker files in a stable order."""
from data24 import R,csv,sys,Path,play
def read(tag):
    archived='saved' in sys.argv
    paths=[R/(tag+'.csv')] if archived else [Path(tag+'_'+str(j)+'.csv') for j in range(8)]
    rows=[]
    for p in paths:
        with p.open() as f:
            c=csv.DictReader(f)
            rows.extend({k:v.strip() for k,v in r.items()} for r in c)
    rows.sort(key=lambda r:(int(r['id']),int(r.get('arm',0))))
    if not archived and 'combine' in sys.argv:
        with open(tag+'.csv','w')as f:
            w=csv.DictWriter(f,c.fieldnames,lineterminator='\n')
            w.writeheader();w.writerows(rows)
    return rows
def fixed(tag,d,limits,n):
    rows=read(tag)
    a={(int(r['id']),int(r['arm'])):r for r in rows}
    assert len(rows)==len(a)==n*len(limits)
    assert set(a)=={(k,j) for k in limits for j in range(n)}
    for (k,j),r in a.items():
        p=r['path']
        assert float(r['seconds'])>=0 and int(r['expanded'])>=0
        if p:assert len(p)<limits[k] and play(p,d[k][0])==tuple(range(25))
    return a
def timed(tag,d,ids):
    rows=read(tag)
    a={int(r['id']):r for r in rows}
    assert len(rows)==len(a)==len(ids) and set(a)==set(ids)
    for k,r in a.items():
        b,x,kind=d[k]
        p=r['path']
        assert p and play(p,b)==tuple(range(25))
        assert 0<=int(r['lower'])<=len(p)<=int(r['opening'])<=int(r['four'])<=int(r['seed'])
        assert int(r['expanded'])>0 and int(r['rss_kib'])>0 and float(r['seconds'])>0
        assert int(r['began'])==len(r['track'].split())
        if kind in ('deepcubea496','korf50'):assert len(p)>=x
        u=[int(item.split('=')[1]) for item in r['updates'].split()]
        assert u[-1]==len(p) and all(x>y for x,y in zip(u,u[1:]))
    stats(tag,a)
    return a
def stats(tag,a):
    sec=[float(r['seconds']) for r in a.values()]
    rss=max(int(r['rss_kib']) for r in a.values())
    print(tag,len(a),'mean s %.6f'%(sum(sec)/len(a)),'max s',max(sec),'max KiB',rss,'late',sum(v>5 for v in sec),'nodes',sum(int(r['expanded'])for r in a.values()))
    return max(sec)<=5 and rss<=2097152
def compare(tag,ids,a,b):
    x,y=([len(r[k]['path']) for k in ids] for r in [a,b])
    t=[p-q for p,q in zip(x,y)]
    print(tag,len(ids),sum(x),sum(y),'W/T/L',sum(v>0 for v in t),t.count(0),sum(v<0 for v in t),'saved',sum(t))
    return sum(t)
