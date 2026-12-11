#!/usr/bin/env python3
"""Train only on the archived certified-distance train split; select on validation.
Usage: python tools/train_beam_rank_v2.py DIRECTORY
DIRECTORY contains old/new_{train,validation}.csv from artifact16172279096.
Requires numpy and scipy. No test split or evaluation corpus is read.
"""
import csv,itertools,json,sys,hashlib
from pathlib import Path
import numpy as np
from scipy.optimize import minimize
from scipy.special import expit

F=['md','lc','h','misplaced','blank_dist']
EXTRA=['wrong_row','wrong_col','wrong_both','dist_ge3','dist_ge5','dist1']
OLD=np.array([-1.616575198916967,.036147241217365435,.078693050947177809,.076750249790220673,-.068665388554485396,-.01697679050689832])
def read(p,aug):
    rows={}
    for r in csv.DictReader(p.open()):
        b=tuple(int(r[f't{i}']) for i in range(25));d=int(r['distance'])
        ds=[(abs(i//5-t//5),abs(i%5-t%5)) for i,t in enumerate(b) if t!=24]
        extra=[sum(a>0 for a,c in ds),sum(c>0 for a,c in ds),sum(a>0 and c>0 for a,c in ds),sum(a+c>=3 for a,c in ds),sum(a+c>=5 for a,c in ds),sum(a+c==1 for a,c in ds)]
        x=np.array([float(r[k]) for k in F]+(extra if aug else []))
        if b in rows or sorted(b)!=list(range(25)) or not np.isfinite(x).all() or not 0<=x[2]<=d or (d-int(x[2]))%2:raise ValueError('bad row')
        rows[b]=(d,x)
    return rows
def data(rows):
    keys=list(rows);ind={b:i for i,b in enumerate(keys)}
    d=np.array([rows[b][0] for b in keys]);x=np.array([rows[b][1] for b in keys]);p=[]
    for b in keys:
        z=b.index(24);cs=[]
        for q in (z-5,z+5,z-1,z+1):
            if 0<=q<25 and abs(q//5-z//5)+abs(q%5-z%5)==1:
                c=list(b);c[z],c[q]=c[q],c[z];j=ind.get(tuple(c))
                if j is not None:cs.append(j)
        for a,b in itertools.combinations(cs,2):
            if d[a]!=d[b] and x[a,2]==x[b,2]:p.append((a,b) if d[a]<d[b] else (b,a))
    return x,d,np.array(p,dtype=int)
def evaluate(y,x,d,p):
    r=np.maximum(0,y);q=np.floor(r*256+.5);delta=q[p[:,1]]-q[p[:,0]]
    return dict(n=len(x),pairs=len(p),accuracy=float(np.mean((delta>0)+.5*(delta==0))),correct=int(sum(delta>0)),ties=int(sum(delta==0)),mae=float(np.mean(abs(x[:,2]+r-d))),rmse=float(np.sqrt(np.mean((x[:,2]+r-d)**2))))
def train(files,aug):
    sets=[read(p,aug) for p in files]
    if any(a.keys()&b.keys() for a,b in itertools.combinations(sets,2)):raise ValueError('overlap')
    x,d,p=data(sets[0]|sets[1]);vx,vd,vp=data(sets[2]|sets[3]);hx,hd,hp=data(sets[3])
    mu=x.mean(0);sd=np.maximum(x.std(0),1e-9)
    def design(x,degree):
        z=(x-mu)/sd;a=[np.ones(len(z)),*z.T]
        if degree==2:a.extend(z[:,i]*z[:,j] for i in range(5) for j in range(i,5))
        return np.array(a).T
    candidates=[]
    for degree in ((1,) if aug else (1,2)):
        a=design(x,degree);b=design(vx,degree);c=design(hx,degree);y=d-x[:,2]
        pd=a[p[:,1]]-a[p[:,0]];reg=np.r_[0.,np.ones(a.shape[1]-1)]
        ata=a.T@a/len(a);aty=a.T@y/len(a)
        for lam in (.001,.01,.1):
            ridge=np.linalg.solve(ata+lam*np.diag(reg),aty)
            for alpha in (0.,.5,2.,8.,32.):
                def obj(w):
                    e=a@w-y;z=pd@w
                    return np.mean(e*e)/2+lam*np.sum(reg*w*w)/2+alpha*np.logaddexp(0,-z).mean(),ata@w-aty+lam*reg*w-alpha*pd.T@expit(-z)/len(z)
                fit=minimize(obj,ridge,jac=True,method='L-BFGS-B',options={'maxiter':2000,'ftol':1e-12,'gtol':1e-8})
                if not fit.success:raise RuntimeError(fit.message)
                w=fit.x
                candidates.append(dict(degree=degree,lam=lam,alpha=alpha,w=w.tolist(),train=evaluate(a@w,x,d,p),validation=evaluate(b@w,vx,vd,vp),hard_validation=evaluate(c@w,hx,hd,hp)))
    best=min(candidates,key=lambda r:(-r['validation']['accuracy'],r['validation']['mae'],r['degree']))
    return dict(features=F+(EXTRA if aug else []),mean=mu.tolist(),scale=sd.tolist(),baseline=evaluate(OLD[0]+vx[:,:5]@OLD[1:],vx,vd,vp),baseline_hard=evaluate(OLD[0]+hx[:,:5]@OLD[1:],hx,hd,hp),selected=best,candidates=candidates,input_sha256={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in files},test_evaluated=False)
def main():
    root=Path(sys.argv[1]);files=[root/f'{a}_{b}.csv' for b in ('train','validation') for a in ('old','new')]
    for aug,name in ((False,'rank_v2.json'),(True,'rank_aug.json')):
        r=train(files,aug);(root/name).write_text(json.dumps(r,indent=2)+'\n')
        w=np.array(r['selected']['w']);mu=np.array(r['mean']);sd=np.array(r['scale'])
        if r['selected']['degree']==1:
            coef=w[1:]/sd;print(name,'raw weights:',[float(w[0]-coef@mu),*coef.tolist()])
        print(name,json.dumps(r['selected']))
if __name__=='__main__':main()
