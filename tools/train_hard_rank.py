#!/usr/bin/env python3
"""Train/validation only; predictions are ordering scores, never bounds."""
import argparse,csv,itertools,json,math
from pathlib import Path
import numpy as np
F=['md','lc','h','pdb_min','pdb_max','pdb_spread','res_min','res_max','res_sum','res_nonzero','misplaced','blank_dist']
def read(path):
    rows={}
    for r in csv.DictReader(path.open()):
        b=tuple(int(r[f't{i}']) for i in range(25)); d=int(r['distance']);x=np.array([float(r[k]) for k in F])
        if b in rows or sorted(b)!=list(range(25)) or not np.isfinite(x).all() or not 0<=x[2]<=d or (d-int(x[2]))%2:raise ValueError('bad row')
        rows[b]=(d,x)
    if not rows:raise ValueError('empty features')
    return rows
def pairs(rows):
    out=[]
    for b in rows:
        z=b.index(24);children=[]
        for q in (z-5,z+5,z-1,z+1):
            if 0<=q<25 and abs(q//5-z//5)+abs(q%5-z%5)==1:
                c=list(b);c[z],c[q]=c[q],c[z];c=tuple(c)
                if c in rows:children.append(c)
        for a,b in itertools.combinations(children,2):
            da,xa=rows[a];db,xb=rows[b]
            if da!=db and xa[2]==xb[2]:out.append((a,b))
    return out
def design(rows,mu,sd):
    return np.array([[1.,*((x-mu)/sd)] for _,x in rows.values()]),np.array([d-x[2] for d,x in rows.values()])
def evaluate(rows,ps,mu,sd,w):
    pred={b:float(x[2]+max(0.,np.r_[1.,(x-mu)/sd]@w)) for b,(d,x) in rows.items()}
    err=np.array([pred[b]-d for b,(d,x) in rows.items()]);dist=np.array([d for d,x in rows.values()]);v=np.array([(pred[a]-pred[b])*(rows[a][0]-rows[b][0]) for a,b in ps]);good=int(sum(v>1e-8));ties=int(sum(abs(v)<=1e-8))
    return dict(n=len(rows),mae=float(abs(err).mean()),rmse=float(np.sqrt(np.mean(err**2))),over=int(sum(err>1e-8)),hard80_n=int(sum(dist>=80)),hard80_mae=float(abs(err[dist>=80]).mean()) if any(dist>=80) else None,pairs=len(ps),correct=good,ties=ties,wrong=len(ps)-good-ties,accuracy=(good+.5*ties)/len(ps) if ps else None)
def run(oldtr,newtr,oldva,newva):
    sets=[set(x) for x in (oldtr,newtr,oldva,newva)]
    if any(a&b for a,b in itertools.combinations(sets,2)):raise ValueError('overlap')
    tr=oldtr|newtr;va=oldva|newva;tp=pairs(tr);vp=pairs(va);hp=pairs(newva)
    if not tp or not vp or not hp:raise ValueError('insufficient ranking pairs')
    x=np.array([x for d,x in tr.values()]);mu=x.mean(0);sd=np.maximum(x.std(0),1e-9);a,y=design(tr,mu,sd);p=np.array([np.r_[0.,(tr[u][1]-tr[v][1])/sd] for u,v in tp]);q=np.array([tr[u][0]-tr[v][0] for u,v in tp]);reg=np.diag([0.]+[1.]*len(F)); candidates=[]
    for lam in (.001,.01,.1,1.):
        for alpha in (0.,.5,2.):
            w=np.linalg.solve(a.T@a/len(a)+alpha*(p.T@p/len(p))+lam*reg,a.T@y/len(a)+alpha*(p.T@q/len(p)))
            v=evaluate(va,vp,mu,sd,w);hard=evaluate(newva,hp,mu,sd,w)
            candidates.append(dict(lam=lam,alpha=alpha,weights=w.tolist(),validation=v,new_validation=hard))
    # Freeze selection before inspecting test: maximize pooled sibling accuracy,
    # break ties by pooled MAE, then fixed iteration order. Report MAE-only comparator.
    selected=min(candidates,key=lambda c:(-c['validation']['accuracy'],c['validation']['mae']))
    ridge=min((c for c in candidates if c['alpha']==0),key=lambda c:c['validation']['mae'])
    zero=np.zeros(len(F)+1)
    return dict(features=F,train_n=len(tr),train_pairs=len(tp),baseline=evaluate(va,vp,mu,sd,zero),baseline_new=evaluate(newva,hp,mu,sd,zero),mean=mu.tolist(),scale=sd.tolist(),selected=selected,ridge_mae=ridge,candidates=candidates,test_evaluated=False)
def main():
    p=argparse.ArgumentParser();p.add_argument('old_train',type=Path);p.add_argument('new_train',type=Path);p.add_argument('old_validation',type=Path);p.add_argument('new_validation',type=Path);p.add_argument('out',type=Path);p.add_argument('--source',required=True,choices=['lc_fixture','actual_pdb']);a=p.parse_args();r=run(*(read(x) for x in (a.old_train,a.new_train,a.old_validation,a.new_validation)));r['source']=a.source;a.out.write_text(json.dumps(r,indent=2,allow_nan=False)+'\n');print(json.dumps({k:v for k,v in r.items() if k not in ('candidates','mean','scale')},indent=2))
if __name__=='__main__':main()
