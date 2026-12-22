"""Check repository CSVs, or import raw outputs with --import-run and --import-local."""
from corpus import corpus,generate,ROOT
from analyze import dump,load,sign,np
from pathlib import Path
import collections,argparse
out=ROOT/'benchmarks/relative_diversity'
localmiss={int(s.split()[0]) for s in (out/'localmiss.in').read_text().splitlines()}
def report(name,d,arms,budget):
    print('\n',name, len(d),'boards, budget',budget)
    ix=np.array(list(d))
    def vec(m,k):
        return np.array([p[m][k] for p in d.values()],dtype=float if k in ['seconds','beam_s','tail_s'] else int)
    k=vec(arms[0],'opt')
    assert (k<0).all() or (k>0).all()
    known=(k>0).all()
    x=vec(arms[0],'length')
    rng=np.random.default_rng(241222)
    boots=rng.integers(len(ix),size=(20000,len(ix)),dtype=np.int32)
    def ci(v):return np.round(np.percentile(v[boots].mean(axis=1),[2.5,97.5]),4).tolist()
    for m in arms:
        y=vec(m,'length');t=vec(m,'seconds')
        assert (t>0).all() and (t<budget+5).all()
        assert (vec(m,'rev')<=vec(m,'relative')).all() and (vec(m,'relative')<=vec(m,'beam')).all()
        print('arm',m,'mean length %.5f'%y.mean(),'mean/p95/max s %.4f %.4f %.4f'%(t.mean(),np.percentile(t,95),t.max()),'late',ix[t>budget].tolist(),'RSSMiB %.2f'%(max(vec(m,'rss_kib'))/1024))
        print('  proof',sum(vec(m,'lower')==y),'mean passes/beamSec/tailSec %.2f %.4f %.4f'%(vec(m,'passes').mean(),vec(m,'beam_s').mean(),vec(m,'tail_s').mean()),'mean beam expansions',round(vec(m,'beam_e').mean()))
        if known:
            err=y-k
            print('  errors',dict(sorted(collections.Counter(err.tolist()).items())),'mean extra %.6f'%err.mean(),'stage exact',*[int(sum(vec(m,s)==k)) for s in ('beam','relative','rev','length')])
            if name=='public' and budget==30:print('  missed',ix[y!=k].tolist())
        if m==arms[0]:continue
        v=x-y;w,l=int(sum(v>0)),int(sum(v<0))
        print('  vs',arms[0],'W/T/L',w,len(x)-w-l,l,'total saved',v.sum(),'p %.6g'%sign(w,l),'mean %.4f'%v.mean(),ci(v))
        if known:
            delta=(y==k).astype(int)-(x==k).astype(int)
            print('  exact gain/loss',sum(delta>0),sum(delta<0),'change pp %.4f'%(100*delta.mean()),ci(100*delta),'McNemar %.6g'%sign(int(sum(delta>0)),int(sum(delta<0))))
            if name=='public':
                for title,s in [('outside21',~np.isin(ix,list(localmiss))),('dist>=98',k>=98)]:
                    print(' ',title,int(sum(s)),int(sum(s&(x==k))),int(sum(s&(y==k))),'wins losses saved',int(sum(v[s]>0)),int(sum(v[s]<0)),int(sum(v[s])))
                if budget==30:print('  gains',ix[delta>0].tolist(),'losses',ix[delta<0].tolist())
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--import-run',type=Path)
    parser.add_argument('--import-local',nargs='+',type=Path)
    parser.add_argument('--only-local',action='store_true')
    parser.add_argument('--only-run',action='store_true')
    args=parser.parse_args()
    if not args.only_run:
        file=out/'repeat56.csv'
        pair=load(args.import_local or [file],{i:(k,b) for i,k,*b in generate()},[11,12])
        if args.import_local:dump([p[m] for p in pair.values() for m in (11,12)],file)
        report('repeat56',pair,[11,12],30)
    if args.only_local:return
    cases={i:(k,b) for i,k,*b in corpus()}
    assert len(cases)==640
    for tag,arms,budget in [('long',[11,12],30),('short',[9,14,15,16],5)]:
        paths=[out/('arm_%d.csv'%m) for m in arms]
        d=load([args.import_run/(tag+'.csv')] if args.import_run else paths,cases,arms)
        if args.import_run:
            for m,p in zip(arms,paths):dump([v[m] for v in d.values()],p)
        for name,lo,hi in [('public',1,496),('Korf',1001,1050),('fresh94',4001,4094)]:
            report(name,{i:d[i] for i in range(lo,hi+1)},arms,budget)
if __name__=='__main__':main()
