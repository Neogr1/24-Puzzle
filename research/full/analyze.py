"""Recompute paired results. NumPy only for deterministic paired bootstrap CIs."""
from pathlib import Path
import sys,csv,collections,statistics as st
import numpy as np
from score import replay,sign
from fresh import generate
ROOT=Path(__file__).resolve().parents[2]
DIR=ROOT/'benchmarks'/'relative_full'
def dump(rows,f):
    with open(f,'w') as w:
        writer=csv.DictWriter(w,fieldnames=list(rows[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
def load(paths,inputs,arms):
    d=collections.defaultdict(dict)
    for path in paths:
        for r in csv.DictReader(open(path)):
            i,arm=int(r['case']),int(r['mode'])
            assert i in inputs and arm in arms and arm not in d[i]
            k,b=inputs[i]
            replay(b,r['path'])
            L=len(r['path'])
            assert L==int(r['length']) and k==int(r['opt'])
            assert L<=int(r['rev'])<=int(r['beam']) and int(r['lower'])<=L
            if k>=0:assert int(r['lower'])<=k<=L and (L-k)%2==0
            d[i][arm]=r
    assert set(d)==set(inputs) and all(set(p)==set(arms) for p in d.values())
    return dict(sorted(d.items()))
def report(d,arms,budget,known=True):
    n=len(d)
    print(n,'cases')
    def vec(m,k):
        return np.array([float(p[m][k]) if k=='seconds' else int(p[m][k]) for p in d.values()])
    k=vec(arms[0],'opt')
    for m in arms:
        length=vec(m,'length');t=vec(m,'seconds')
        gap=length-vec(m,'lower')
        print('arm',m,'length %.5f'%length.mean(),'mean gap %.5f'%gap.mean(),'lower=length',sum(gap==0),'mean/p95/max s %.4f %.4f %.4f'%(t.mean(),np.percentile(t,95),t.max()),'late',sum(t>budget),'RSSMiB %.1f'%(max(vec(m,'rss_kib'))/1024))
        if known:
            err=length-k
            print('  errors',dict(sorted(collections.Counter(err.tolist()).items())),'mean/p95',round(err.mean(),5),np.percentile(err,95),'stage exact',*[int(sum(vec(m,s)==k)) for s in ('beam','relative','rev','length')])
    if len(arms)==1:return
    for a,c in ([arms[:2]] if len(arms)==2 else [arms[:2],arms[::2],arms[1:]]):
        x=vec(a,'length');y=vec(c,'length')
        v=x-y;w,l=int(sum(v>0)),int(sum(v<0))
        print(a,'to',c,'W/T/L',w,n-w-l,l,'sum',v.sum(),'p %.5g'%sign(w,l))
        rng=np.random.default_rng(241222)
        boots=rng.integers(n,size=(20000,n),dtype=np.int32)
        def ci(v):
            return np.round(np.percentile(v[boots].mean(axis=1),[2.5,97.5]),4)
        print('  saved',round(v.mean(),4),ci(v))
        if known:
            delta=(y==k).astype(int)-(x==k).astype(int)
            print('  exact gain/loss',sum(delta>0),sum(delta<0),'pp',round(100*delta.mean(),4),ci(100*delta),'McNemar %.5g'%sign(int(sum(delta>0)),int(sum(delta<0))))
            ix=np.array(list(d))
            skip={int(l.split()[0]) for l in open(DIR/'screen.in')}
            pilot={int(l.split()[0]) for l in open(ROOT/'benchmarks/relative_phase/pilot.in')}
            cuts=[('outside screen',~np.isin(ix,list(skip))),('outside pilots',~np.isin(ix,list(skip|pilot))),('distance>=98',k>=98),('distance<98',k<98)]
            if c==7:
                cuts.extend([('no corner in control',vec(a,'corner')<0),('had corner in control',vec(a,'corner')>=0),('same initial lengths',vec(a,'beam')==vec(c,'beam'))])
            for name,mask in cuts:
                print(' ',name,int(sum(mask)),'exact',int(sum(mask&(x==k))),int(sum(mask&(y==k))),'wins',sum(v[mask]>0),'losses',sum(v[mask]<0),'saved',sum(v[mask]))
            print('  gains',ix[delta>0].tolist(),'losses',ix[delta<0].tolist())
def readpublic(path,size=496):
    inp={}
    for l in open(path):
        if not l.strip() or l.startswith('#'):continue
        i,k,*b=map(int,l.split())
        assert i not in inp
        inp[i]=k,b
    assert len(inp)==size
    return inp
def analyze(name,*src):
    arms={'reverse':[0,7],'rank':[0,8,9],'learned':[0,10],'fresh':[0,7,11],'random5':[0,8,9],'korf':[0,10],'subset':[0,8,9]}[name]
    known=name not in ('fresh','random5')
    inputfile=ROOT/'benchmarks/deepcubea496.txt'
    inputs=readpublic(inputfile) if known else {i:(k,b) for i,k,*b in generate()}
    if name=='korf':inputs=readpublic(DIR/'korf.in',50)
    if name=='subset':inputs=readpublic(DIR/'subset.in',42)
    paths=src or sorted(DIR.glob(name+'_*.csv'))
    d=load(paths,inputs,arms)
    if src:
        for m in arms:
            dump([p[m] for p in d.values()],DIR/(name+'_'+str(m)+'.csv'))
    report(d,arms,5 if name in ('rank','random5','subset') else 30,known)
if __name__=='__main__':analyze(*sys.argv[1:])
