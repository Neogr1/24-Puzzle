# Fit an additive residual from subpaths of our previously solved uniform boards only.
import numpy as np,csv,glob
from pathlib import Path
def data(w):
    rng=np.random.default_rng(1193+w)
    n=w*w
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
            d=rng.integers(5,l,size=900)
            a=(rng.random(len(d))*(l-d)).astype(int)
            left=np.where(rng.integers(0,2,size=len(d)),a,a+d);right=a+a+d-left
            rel=np.take_along_axis(chain[right].argsort(1),chain[left],1)
            yield rel,bl[left],d
def features(w,b,z):
    n=w*w;p=np.arange(n);good=(p!=z[:,None]);ix=np.arange(len(z))[:,None]
    x=b%w-p%w;y=b//w-p//w
    md=((abs(x)+abs(y))*good).sum(1)
    f=np.zeros((len(z),49+625),np.float32)
    np.add.at(f,(ix,np.maximum(abs(x),abs(y))*7+np.minimum(abs(x),abs(y))),good&(b!=p))
    for offset,along,across in [(1,x,y),(w,y,x)]:
        i=p[p%w<w-1]if offset==1 else p[p//w<w-1];j=i+offset
        a=np.clip(along[:,i],-2,2);c=np.clip(-along[:,j],-2,2)
        u=np.clip(across[:,i],-2,2);v=np.clip(across[:,j],-2,2)
        def key(a,u,c,v):return ((a+2)*5+u+2)*25+(c+2)*5+v+2
        k=np.minimum.reduce([key(a,u,c,v),key(a,-u,c,-v),key(c,v,a,u),key(c,-v,a,-u)])
        np.add.at(f,(ix,49+k),good[:,i]&good[:,j]&((b[:,i]!=i)|(b[:,j]!=j)))
    return f,md
if __name__=="__main__":
    for w in (6,7):
        X=[];Y=[]
        for b,z,d in data(w):
            f,m=features(w,b,z)
            X.append(f);Y.append(d-m)
        X=np.vstack(X);Y=np.concatenate(Y)
        g=X.T@X;h=X.T@Y
        coef=np.linalg.solve(g+np.diag([1000]*49+[4000]*625),h)
        print(w,len(X),np.round(coef[:49].reshape(7,7),2),np.std(Y-X@coef),flush=True)
        Path(f'weights{w}.inc').write_text(','.join(map(str,np.round(100*coef).astype(int)))+'\n')
