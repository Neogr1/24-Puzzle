import numpy as np
a=np.loadtxt('dual.dat')
assert len(set(a[:,0]))==96
print('group,n,wideNodes,halfNodes,widePositive,halfPositive,wideOnly,halfOnly,wideMore,halfMore,lossPerMillionSaved,avgLoss')
for label,x in [('all',a),('below',a[a[:,2]<0]),('above',a[a[:,2]>=0])]+[('q'+str(i+1),g)for i,g in enumerate(np.array_split(a[a[:,2].argsort()],4))]:
    n,w=x[:,3].sum(),x[:,4].sum()
    g=x[:,5].clip(0);h=x[:,6].clip(0)
    print(label,len(x),int(n),int(w),int(g.sum()),int(h.sum()),((g>0)&(h==0)).sum(),((h>0)&(g==0)).sum(),(g>h).sum(),(h>g).sum(),round(1e6*(g-h).sum()/(n-w),4),round((g-h).mean(),4),sep=',')
rng=np.random.default_rng(515)
stats=[]
for x in [a[a[:,2]<0],a[a[:,2]>=0]]:
    stats.append(np.stack([np.bincount(x[:,0].astype(int),weights=y,minlength=96)for y in (x[:,5].clip(0)-x[:,6].clip(0),x[:,3]-x[:,4])]))
ix=rng.integers(0,96,(10000,96))
v=[s[:,ix].sum(axis=2)for s in stats]
d=[x[0]/x[1]*1e6 for x in v]
for label,x in zip(['below','above','above-minus-below'],d+[d[1]-d[0]]):
    print(label,'95%',np.quantile(x,[.025,.975]))
print('pass group,below N,above N,below return,above return')
for l,h in [(4,8),(8,16),(16,32),(32,64),(64,1200)]:
    x=a[(a[:,1]>=l)&(a[:,1]<h)]
    def rate(x):
        if len(x)==0:return None
        return round(1e6*(x[:,5].clip(0)-x[:,6].clip(0)).sum()/(x[:,3]-x[:,4]).sum(),2)
    low=x[x[:,2]<0];high=x[x[:,2]>=0]
    print(l,len(low),len(high),rate(low),rate(high))
