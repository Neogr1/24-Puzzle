#!/usr/bin/env python3
"""Feature ablation of frozen hard-rank train/validation data, no test access."""
import argparse,csv,itertools,json
from pathlib import Path
import numpy as np
from train_hard_rank import F,read,pairs
def run(data):
    a,b,c,d=[read(data/(i+'.csv')) for i in ['old_train','new_train','old_validation','new_validation']]
    if any(set(u)&set(v) for u,v in itertools.combinations([a,b,c,d],2)):raise ValueError('overlap')
    tr=a|b;va=c|d
    def arr(r):return np.array([x for _,x in r.values()]),np.array([n for n,_ in r.values()])
    def indices(r):
        ix={b:i for i,b in enumerate(r)}
        return np.array([(ix[u],ix[v]) for u,v in pairs(r)],dtype=int)
    x,y=arr(tr);v,t=arr(va);h,j=arr(d);p,q,s=map(indices,(tr,va,d));out={}
    def measure(x,d,p,mu,sd,w,idx):
        pred=x[:,2]+np.maximum(0,w[0]+((x[:,idx]-mu)/sd)@w[1:]);e=pred-d
        z=(pred[p[:,0]]-pred[p[:,1]])*(d[p[:,0]]-d[p[:,1]])
        good=int(sum(z>1e-8));ties=int(sum(abs(z)<=1e-8))
        return dict(mae=float(abs(e).mean()),hard80_mae=float(abs(e[d>=80]).mean()),over=int(sum(e>1e-8)),pairs=len(p),good=good,ties=ties,accuracy=(good+.5*ties)/len(p))
    for name,idx in [('full',list(range(12))),('cheap',[0,1,2,10,11]),('cheap3',[0,1,2]),('cheap4',[0,1,2,10])]:
        mu=x[:,idx].mean(0);sd=np.maximum(x[:,idx].std(0),1e-9);a=np.c_[np.ones(len(x)),(x[:,idx]-mu)/sd]
        dif=a[p[:,0]]-a[p[:,1]];dy=y[p[:,0]]-y[p[:,1]];reg=np.diag([0]+[1]*len(idx));cs=[]
        for lam in [.001,.01,.1,1.]:
            for alpha in [0.,.5,2.]:
                w=np.linalg.solve(a.T@a/len(a)+alpha*(dif.T@dif/len(dif))+lam*reg,a.T@(y-x[:,2])/len(a)+alpha*(dif.T@dy/len(dif)))
                m=measure(v,t,q,mu,sd,w,idx);n=measure(h,j,s,mu,sd,w,idx)
                cs.append(dict(lam=lam,alpha=alpha,validation=m,new_validation=n,weights=w.tolist()))
        best=min(cs,key=lambda c:(-c['validation']['accuracy'],c['validation']['mae']))
        best['features']=[F[i] for i in idx];best['mean']=mu.tolist();best['scale']=sd.tolist();out[name]=best
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('data',type=Path);p.add_argument('out',type=Path);a=p.parse_args();a.out.write_text(json.dumps(run(a.data),indent=2,allow_nan=False)+'\n')
