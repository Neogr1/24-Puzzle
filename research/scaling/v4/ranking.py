from pathlib import Path
import numpy as np
from scipy.optimize import minimize
from scipy.special import expit
from fit import data,features
def contrast(w):
    import glob,csv
    rng=np.random.default_rng(920+w)
    n=w*w;p=np.arange(n)
    dist=abs(p[:,None]//w-p//w)+abs(p[:,None]%w-p%w)
    adj=np.stack([p-w,p+w,p-1,p+1],1)
    adj=np.where((adj<0)|(adj>=n)|(dist[p[:,None],adj%n]!=1),-1,adj)
    boards={int(r['case']):list(map(int,r['board'].split()))for r in csv.DictReader(open(f'../v2/test/input{w}.csv'))}
    for f in sorted(glob.glob(f'../v2/test/*{w}_*.csv')):
        for r in csv.DictReader(open(f)):
            if int(r['length'])<=0:continue
            b=boards[int(r['case'])][:];z=b.index(n-1)
            chain=[b[:]];bl=[z]
            for c in r['path']:
                q=z+dict(U=-w,D=w,L=-1,R=1)[c]
                b[z],b[q]=b[q],b[z];z=q;chain.append(b[:]);bl.append(z)
            assert b==list(range(n))
            chain=np.array(chain);bl=np.array(bl);l=len(chain)
            N=1200
            d=rng.integers(12,l,size=N)
            a=(rng.random(N)*(l-d)).astype(int)
            u=np.where(rng.integers(0,2,size=N),a,a+d);v=a+a+d-u
            sign=np.sign(v-u); span=rng.integers(1,12,size=N)
            target=chain[v].argsort(1)
            end=u+span*sign
            pos=np.take_along_axis(target,chain[end],1)
            neg=np.take_along_axis(target,chain[u],1)
            z=bl[u];last=bl[u+sign];rows=np.arange(N)
            for j in range(11):
                q=adj[z];tiles=neg[rows[:,None],q]
                bad=(q<0)|(q==last[:,None])
                down=dist[tiles,z[:,None]]<dist[tiles,q]
                score=rng.random(q.shape)+down*(rng.random((N,1))<.78)-3*bad
                dest=q[rows,score.argmax(1)]
                dest=np.where(j<span,dest,z)
                neg[rows,dest],neg[rows,z]=neg[rows,z],neg[rows,dest]
                last,z=z,dest
            f,m=features(w,pos,bl[end]);g,h=features(w,neg,z)
            yield np.column_stack((f-g,m-h))
for w in (6,7):
    X=np.vstack(list(contrast(w))).astype('f')
    reg=np.array([60]*49+[140]*625+[1],dtype='f')
    def obj(t):
        t=t.astype('f');v=X@t
        return float(np.logaddexp(0,v).sum()+.5*(reg*t)@t),X.T@expit(v)+reg*t
    res=minimize(obj,np.zeros(X.shape[1]),jac=True,method='L-BFGS-B',options={'maxiter':130})
    coef=res.x[:-1]/res.x[-1]
    print(w,res.fun,res.x[-1],np.round(coef[:49].reshape(7,7),2),flush=True)
    Path(f'rank{w}.inc').write_text(','.join(map(str,np.round(100*coef).astype(int)))+'\n')
