"""Separate holdout with a fixed policy after the first paired A split. Reuse IDs plus a new offset."""
from data24 import R,V,sys,Path,sample,dump
from measure import timed,stats,compare,fixed
from learn import pool,dedup
from design import win,wide
from math import comb
def guarded():
    base=(V/'chosen.cfg').read_text().splitlines()
    routes=[
        [17,10,6,12],
        [win[4],win[5]],
        [win[7],0,1,3,8,6,20],
        [win[6],2,9],
        [win[0],win[1],5,2,16,7],
        [0,wide,2,12,10,4]]
    out=['-21 0 0 94 0 0 0']
    for i,items in enumerate(routes):
        out.append('-20 %d 0 0 0 0 0'%i)
        seq=items+[0,1,2,9,10,11,3,4,5,7,12,13]
        out.extend(dedup([pool[m]if type(m)==int else m for m in seq]))
    out+=['-20 6 0 0 0 0 0']+base[:3]+[win[0],pool[4],pool[7],pool[3],pool[5],pool[6],pool[8]]
    assert out[out.index('-20 6 0 0 0 0 0')+1:][:3]==base[:3]
    return '\n'.join(out)+'\n'
def second():
    d,g=sample(198738245)
    prev,_=sample()
    boards={v[0]for v in prev.values()}
    shift=lambda k:k+100000 if k>=600000 else k
    assert all(v[0]not in boards for k,v in d.items() if k>=600000)
    return {shift(k):v for k,v in d.items()},{t:list(map(shift,ids)) for t,ids in g.items()}
def evaluate():
    d,g=second()
    if 'prep' in sys.argv:
        for t,ids in g.items():dump('next'+t,d,ids)
        Path('guarded.cfg').write_text(guarded())
        return
    assert (R/'guarded.cfg').read_text()==guarded()
    a,b=[timed(t+'A',d,g['A'])|timed(t+'B',d,g['B']) for t in ['before','after']]
    ok=stats('before',a) and stats('after',b)
    assert all(a[k]['lower']==b[k]['lower'] for k in d)
    fresh=sorted(k for k in d if k>=700000)
    pub=sorted(k for k in d if d[k][2]in ('deepcubea496','korf50'))
    dev=sorted(k for k in d if k<600000)
    def hits(ids,r):return sum(len(r[k]['path'])<=d[k][1]for k in ids)
    red=[]
    for name,ids in [('development',dev),('optimal22',pub),('fresh',fresh)]+[(name,[k for k in d if d[k][2]==name])for name in sorted({v[2]for v in d.values()})]:
        saved=compare('second '+name,ids,a,b)
        if name in ['development','fresh']:red.append(saved)
        if ids[0] in dev:print('target hits',name,hits(ids,a),hits(ids,b))
    red.append(hits(pub,b)-hits(pub,a))
    print('second screen',ok and min(red)>=0 and max(red)>0,red)
    diff=[len(a[k]['path'])-len(b[k]['path']) for k in fresh]
    w,l=sum(x>0 for x in diff),sum(x<0 for x in diff)
    print('second paired sign p',min(1.,2*sum(comb(w+l,j) for j in range(min(w,l)+1))/2**(w+l)))
    for k in sorted(d):
        x,y=len(a[k]['path']),len(b[k]['path'])
        if x!=y or (k in dev and y>d[k][1]):
            print('second delta',k,d[k][2],x,y,a[k]['lower'],a[k]['updates'],'vs',b[k]['updates'])
    # Reusing a schedule does not guarantee reaching all three attempts within a wall-time cap.
    def record(r):
        return [t.split('=')[1]for t in r['track'].split()[:3]]
    for label,ids in [('high',[k for k in fresh if int(a[k]['lower'])>=94]),
                      ('other',[k for k in fresh if int(a[k]['lower'])<94])]:
        compare('second '+label,ids,a,b)
        if label=='high':
            for v in [a,b]:print('started >=3',sum(len(record(v[k]))==3 for k in ids),'/',len(ids))
            identical=sum(len(record(a[k]))==3 and record(a[k])==record(b[k])for k in ids)
            print('first three matching lengths and expansion counts',identical,'/',len(ids))
    def cap(k):return min(len(a[k]['path']),len(b[k]['path']),d[k][1])
    if 'bounds' in sys.argv:
        with open('secondcheck.in','w') as f:
            for k in fresh: print(k,cap(k),*d[k][0],file=f)
        return
    z=fixed('secondverify',d,{k:cap(k)for k in fresh},3)
    best={k:min([cap(k)]+[len(z[k,j]['path'])for j in range(3) if z[k,j]['path']])for k in fresh}
    print('second extra shorter',[(k,cap(k),best[k])for k in fresh if best[k]<cap(k)])
    for group in ['all','uniform','walk80','walk300','md96']:
        sub=[k for k in fresh if group=='all' or d[k][2]==group]
        for name,x in [('before',a),('after',b)]:
            exc=[len(x[k]['path'])-best[k]for k in sub]
            assert min(exc)>=0 and all(int(x[k]['lower'])<=best[k] for k in sub)
            print('second pool',group,name,len(sub),exc.count(0),'mean',round(sum(exc)/len(sub),6),'max',max(exc),'certified',sum(int(x[k]['lower'])==len(x[k]['path']) for k in sub))
if __name__=='__main__':evaluate()
