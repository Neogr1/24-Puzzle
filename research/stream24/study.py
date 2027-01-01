"""Deterministic selection and validation. PDBs are not needed to audit the CSVs."""
from plan import *
import statistics as st
from math import comb
def dataset(tag,boards,ids,mode,cap):
    files=[R/(tag+'.csv')] if 'saved' in sys.argv else [Path(f'{tag}_{j}.csv')for j in range(8)]
    rows={}
    for j,path in enumerate(files):
        with path.open()as f:
            part=list(csv.DictReader(f))
        if len(files)==8:assert [int(r['id'])for r in part]==ids[j::8],path
        for raw in part:
            r={k:v.strip()for k,v in raw.items()}
            k=int(r['id'])
            assert k not in rows
            board,ref,name=boards[k]
            seq=r['path']
            assert seq and play(seq,board)==tuple(range(25))
            assert int(r['mode'])==mode and int(r['cap'])==cap
            assert 0<int(r['expanded'])<=(cap or 1<<61)
            assert 0<=int(r['lower'])<=len(seq)<=int(r['opening'])<=int(r['four'])<=int(r['seed'])
            assert float(r['seconds'])>0 and int(r['rss_kib'])>0
            assert int(r['hits'])<=int(r['queries']) and len(r['track'].split())==int(r['began'])
            if name in ('deepcubea496','korf50'):assert len(seq)>=ref
            a=curve(r)
            assert [v for _,v in a]==[int(t.split('=')[1])for t in r['updates'].split()]
            assert a[-1][1]==len(seq) and a[-1][0]<=int(r['expanded'])
            assert all(u<x and v>y for (u,v),(x,y)in zip(a,a[1:]))
            rows[k]=r
    assert len(rows)==len(ids)and set(rows)==set(ids)
    if 'combine' in sys.argv:
        with open(tag+'.csv','w')as f:
            w=csv.DictWriter(f,next(iter(rows.values())).keys(),lineterminator='\n')
            w.writeheader()
            w.writerows(rows[i]for i in sorted(rows))
    return {i:rows[i] for i in ids}
def curve(r):
    return [tuple(map(int,t.split('=')))for t in r['curve'].split()]
def length(r,limit):
    return min(v for u,v in curve(r)if u<=limit)
def same(a,b):
    return [k for k in a if any(a[k][f]!=b[k][f]for f in
            ('lower','path','expanded','curve','track','updates','open_nodes','passes','seed','four','opening'))]
def speed(label,ref,new):
    assert len(ref)==len(new)
    t0,t1=[sum(x) for x in (ref,new)]
    gains=[1-v/u for u,v in zip(ref,new)]
    print(label,len(gains),'sum %.6f %.6f gain %.3f median %.3f faster %d'%(t0,t1,100*(1-t1/t0),100*st.median(gains),sum(x>0 for x in gains)))
    return t1/t0
def pilot():
    d,_,ids,_,_=cases()
    runs={m:[dataset('bench'+str(m)+t,d,ids,m,4200000)for t in 'ab']for m in modes}
    def seconds(m):return [sum(float(a[k]['seconds'])for a in runs[m]) for k in ids]
    choices={}
    for m in modes:
        errors=[same(runs[0][0],x)for x in runs[m]]
        print('mode',m,'different',errors,'runs',*[round(sum(float(r['seconds'])for r in x.values()),5)for x in runs[m]])
        row=runs[m][0]
        print('counts',*[sum(int(r[t])for r in row.values())for t in ['expanded','queries','hits','skipped','ranked']])
        gain=speed('relative to original',seconds(0),seconds(m))
        if not any(errors) and max(int(x['rss_kib'])for a in runs[m]for x in a.values())<=2097152:
            choices[m]=gain
    best=min(choices,key=choices.get)
    if choices[best]>.98:best=0
    print('kernel',best)
    for setting in ('chosen','guarded','splice'):
        put(setting+'Cap',setting,best,6000000)
    put('verifyCap','chosen',0,6000000)
    return best
def public_ids(d,keys):return [k for k in keys if d[k][2] in ('deepcubea496','korf50')]
def fixed(mode):
    d,ids,_,dev,legacy=cases()
    pub=public_ids(d,dev)
    tags=['classic','guard','mixed']
    runs=[dataset(tag,d,ids,mode,6000000)for tag in tags]
    test=confirm()
    verify={k:r for t,keys in test.items()for k,r in dataset('check'+t,d,keys,0,6000000).items()}
    assert len(verify)==32 and not set(verify)&set(cases()[2])
    assert not same(verify,runs[0]),'independent kernel mismatch'
    for keys in [test['A'],test['B'],list(verify)]:
        speed('confirmation',*[[float(m[k]['seconds'])for k in keys]for m in (verify,runs[0])])
    scores=[]
    for tag,a in zip(tags,runs):
        print('fixed',tag,'expansions',sum(int(r['expanded'])for r in a.values()))
        objective=0
        for budget in [3000000,4000000,5000000,6000000]:
            v={k:length(r,budget) for k,r in a.items()}
            counts=[(sum(v[k]<=d[k][1]for k in g),sum(v[k]for k in g))for g in (dev,pub,legacy)]
            print(tag,budget,'dev/public/previous hits and total',counts)
            # Equal relative weight for historical and more recent failures, with a public-miss penalty.
            objective+=counts[0][1]+4*counts[2][1]+2*(len(pub)-counts[1][0])
        scores.append(objective)
    print('diagnostic scores',scores)
    j=min(range(3),key=scores.__getitem__)
    setting=['chosen','guarded','splice'][j]
    print('selected',setting,mode)
    put('base','chosen',0,0)
    put('selected',setting,mode,0)
    put('faster','chosen',mode,0)
    put('order',setting,0,0)
    return setting
def paired(mode):
    d,g=fresh()
    a,b=[dataset(tag+'A',d,g['A'],kernel,0)|dataset(tag+'B',d,g['B'],kernel,0)for tag,kernel in [('old',0),('new',mode)]]
    ok=stats('old',a)and stats('new',b)
    assert all(a[k]['lower']==b[k]['lower']for k in a)
    dev=sorted(k for k in d if k<600000);test=sorted(set(d)-set(dev))
    pub=public_ids(d,dev)
    def hits(x,ids):return sum(len(x[k]['path'])<=d[k][1]for k in ids)
    saved=[]
    for name,ids in [('dev',dev),('public',pub),('fresh',test)]+[(n,sorted(k for k in d if d[k][2]==n))for n in sorted({v[2]for v in d.values()})]:
        delta=compare(name,ids,a,b)
        if name in ('dev','fresh'):saved.append(delta)
        if ids[0] in dev:print(name,'hits',hits(a,ids),hits(b,ids))
    saved.append(hits(b,pub)-hits(a,pub))
    print('screen',ok and min(saved)>=0 and max(saved)>0,saved)
    diff=[len(a[k]['path'])-len(b[k]['path']) for k in test]
    w,l=sum(x>0 for x in diff),sum(x<0 for x in diff)
    print('fresh sign test p',min(1.,2*sum(comb(w+l,i) for i in range(min(w,l)+1))/2**(w+l)))
    for k in sorted(d):
        x,y=len(a[k]['path']),len(b[k]['path'])
        if x!=y or (k in pub and y>d[k][1]):
            print('delta',k,d[k][2],x,y,a[k]['lower'],a[k]['updates'],'vs',b[k]['updates'])
    return a,b
if __name__=='__main__':
    if not __debug__:raise RuntimeError('enable assertions')
    if 'frozen' in sys.argv:
        paired(int(Path('selected.cfg').read_text().split()[1]))
        sys.exit(0)
    setup()
    m=pilot()
    if 'pilot' not in sys.argv:
        fixed(m)
        if 'curves' not in sys.argv:paired(m)
