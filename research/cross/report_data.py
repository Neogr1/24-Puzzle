import numpy as np,collections
from score import sign
def compare(name,d,arms):
    print(name,len(d))
    ix=np.array(list(d))
    def v(m,key,kind=int):return np.array([p[m][key] for p in d.values()],dtype=kind)
    base=arms[0]
    x=v(base,'length');k=v(base,'opt')
    rng=np.random.default_rng(241222)
    for m in arms:
        y=v(m,'length');s=v(m,'seconds',float)
        assert (s>0).all() and (s<10).all()
        assert (y<=v(m,'relative')).all() and (v(m,'relative')<=v(m,'beam')).all()
        print(m,'avg moves %.5f'%y.mean(),'mean p95 max %.5f %.5f %.5f'%(s.mean(),np.percentile(s,95),s.max()),'late',ix[s>5].tolist(),'rss %.2f'%(v(m,'rss_kib').max()/1024),'exp',round(v(m,'beam_e').mean()),'passes %.2f'%v(m,'passes').mean(),'proof',sum(v(m,'lower')==y))
        if (k>=0).all():
            print('  errors',dict(collections.Counter((y-k).tolist())),'mean %.6f'%(y-k).mean(),'stage',*[int(sum(v(m,p)==k))for p in ('beam','relative','length')],'miss',ix[k!=y].tolist())
            if name=='public':print('  dist>=98',sum((k>=98)&(y==k)),'common early outcomes',sum(v(m,'relative')==v(base,'relative')))
        if m!=base:
            g=x-y;win,lose=int(sum(g>0)),int(sum(g<0))
            print('  vs',base,'W/T/L',win,sum(g==0),lose,'saved',g.sum(),'p %.6g'%sign(win,lose))
            if name in ['public','Korf']:print('  gains',ix[(y==k)&(x!=k)].tolist(),'losses',ix[(x==k)&(y!=k)].tolist())
            if name!='all':
                idx=rng.integers(len(g),size=(20000,len(g)),dtype=np.int32)
                diff=100*((y==k).astype(int)-(x==k)) if (k>=0).all() else g
                print('  95% CI',np.round(np.percentile(diff[idx].mean(axis=1),[2.5,97.5]),5).tolist())
