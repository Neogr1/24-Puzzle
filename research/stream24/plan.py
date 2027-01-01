"""Prepare fixed expansion experiments and one frozen wall-clock comparison."""
import csv,random,sys
from pathlib import Path
from functools import lru_cache
R=Path(__file__).resolve().parent
P=R.parent/'prism24'
V=R.parent/'vector24'
sys.path.insert(0,str(P))
from data24 import develop,sample,play,load_known,route,dump
from retest import second
from learn import pool,dedup
from design import win,wide
from measure import compare,stats
@lru_cache(None)
def cases():
    d,old,_=develop()
    d=dict(d)
    base=sorted(d)
    a=sample()[0];b=second()[0]
    # All eight paired changes, plus both prior probes and the Early 33-only hits.
    legacy=[601009,601027,604003,604035,604038,701030,703009,704017,
            601004,604005,704026]
    bank={}
    for tag in 'controlA controlB modelA modelB webA webB beforeA beforeB afterA afterB verify secondverify'.split():
        for r in csv.DictReader((P/(tag+'.csv')).open()):
            k=int(r['id'])
            if k>=600000 and r['path']:
                bank.setdefault(k,[]).append(len(r['path']))
                assert play(r['path'])==(a if k<700000 else b)[k][0]
    others=[i for i,v in sorted(bank.items())if max(v)>min(v) and i not in legacy]
    legacy+=others[:5]
    legacy+=[i for i in sorted(bank)if i not in legacy and i>=704000][:16-len(legacy)]
    for k in legacy:
        d[k]=((a if k<700000 else b)[k][0],min(bank[k]),'previous128')
    assert len(d)==80 and len({v[0]for v in d.values()})==80
    rng=random.Random(7319785)
    ids=sorted(d);rng.shuffle(ids)
    pilot=[20174,351,71019,424,143,200012,200048,10043,
           704017,701030,703009,604038,601027,200014,40272,20134]
    return d,ids,pilot,base,legacy
@lru_cache(None)
def fresh(seed=908317275,offset=200000):
    d,g=sample(seed)
    seen={v[0]for so in [sample()[0],second()[0]]for v in so.values()}
    assert all(v[0] not in seen for k,v in d.items() if k>=600000)
    shift=lambda k:k+offset if k>=600000 else k
    return {shift(k):v for k,v in d.items()},{t:[shift(k) for k in ids]for t,ids in g.items()}
def splice():
    # Retain all public-miss rescue passes. Move learned restarts forward for short plateaus.
    routes=[[17,10,6,12],[win[4],win[5],3],[win[7],0,1,3,8,6,20],
            [win[6],2,9],[win[0],win[1],16,5,2,7],[0,wide,2,12,10,4],
            [0,1,2,win[0],3,4,7,9,10,5,6]]
    out=['-21 0 0 94 0 0 0']
    for i,items in enumerate(routes):
        out.append('-20 %d 0 0 0 0 0'%i)
        seq=items+[0,1,2,3,9,10,11,4,5,7,12,13]
        out.extend(dedup([pool[m]if type(m)==int else m for m in seq]))
    return '\n'.join(out)+'\n'
def config(name,setting,mode,limit):
    data=splice() if setting=='splice' else ((V if setting=='chosen' else P)/(setting+'.cfg')).read_text()
    return f'-60 {mode} {limit} 0 0 0 0\n'+data
def put(name,setting,mode,limit):
    s=config(name,setting,mode,limit)
    if 'saved' in sys.argv:assert (R/(name+'.cfg')).read_text()==s
    else:Path(name+'.cfg').write_text(s)
modes=(0,9,1,3,7)
def confirm():
    _,ids,pilot,_,_=cases()
    byslot=[[k for k in ids[j::8] if k not in pilot]for j in range(8)]
    return {tag:[lane[i] for i in rr for lane in byslot] for tag,rr in [('A',[0,1]),('B',[-2,-1])]}
def setup():
    d,ids,pilot,_,_=cases()
    for m in modes:put('k'+str(m),'guarded',m,4200000)
    if 'saved' in sys.argv:return
    dump('pilot',d,pilot)
    for t,k in confirm().items():dump('kernel'+t,d,k)
    dump('dev80',d,ids)
    ds,g=fresh()
    for t,group in g.items():dump('hold'+t,ds,group)
    print('diagnostic',len(d),'pilot',len(pilot),'validation',len(ds))
if __name__=='__main__':setup()
