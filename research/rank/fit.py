"""Pairwise logistic ranking on expert subpaths vs same-depth diversions."""
import numpy as np
from scipy import sparse,optimize
from scipy.special import expit
import sys

def transform(x,n,s):
    i,j=x//n,x%n
    if s&1:i,j=j,i
    if s&2:i=n-1-i
    if s&4:j=n-1-j
    return i*n+j

def maps():
    sq=np.arange(10000)[:,None]//(10**np.arange(4))%10
    patterns=np.arange(10000)
    for s in range(8):
        out=np.where(sq==9,9,transform(sq,3,sq.dtype.type(s)))
        rep=out@(10**transform(np.arange(4),2,s))
        patterns=np.minimum(patterns,rep)
    tile=np.arange(625)
    for s in range(8):
        tile=np.minimum(tile,25*transform(np.arange(625)//25,5,s)+transform(np.arange(625)%25,5,s))
    return [np.unique(a,return_inverse=True)[1].ravel() for a in [patterns,tile]]

patterns,tile=maps()
npatterns=max(patterns)+1
n=2+npatterns+max(tile)+1
idx=np.arange(25)
corner=idx[(idx%5!=4)&(idx//5!=4)]
def encode(rows):
    x=rows.astype(np.int32)
    b=x[:,3:]
    code=4+3*np.sign(b//5-idx//5)+np.sign(b%5-idx%5)
    z=x[:,0]
    ii=np.arange(len(b))
    a=tile[b+idx*25].astype(np.int32)+2+npatterns
    a[ii,z]=-1
    code[ii,z]=9
    inv=np.empty_like(code)
    inv[ii[:,None],b]=np.where(code==9,9,8-code)
    def blocks(m):
        return 2+patterns[m[:,corner]+10*m[:,corner+1]+100*m[:,corner+5]+1000*m[:,corner+6]]
    col=np.column_stack((np.zeros((len(b),2),np.int32),a,blocks(code),blocks(inv))).astype(np.int32)
    col[:,1]=1
    values=np.ones(col.shape)
    values[:,0]=np.maximum(x[:,1],x[:,2])
    values[:,1]=np.minimum(x[:,1],x[:,2])
    values[ii,2+z]=0
    col[ii,2+z]=0
    values[::2]*=-1
    # Each pair is stored as [expert, diversion].
    out=sparse.csr_matrix((values.ravel(),col.ravel(),np.arange(0,col.size+1,2*col.shape[1],dtype=np.int32)),shape=(len(x)//2,n))
    out.sum_duplicates()
    out.eliminate_zeros()
    return out

def fit(src,out,variant="full"):
    data=np.fromfile(src,dtype=np.uint8).reshape(-1,28)
    assert len(data)==720000
    offset=270*1200
    X=sparse.vstack([encode(chunk) for chunk in np.array_split(data,36)],format='csr')
    if variant=="tiles":
        X.data[(X.indices>=2)&(X.indices<2+npatterns)]=0.
        X.eliminate_zeros()
    else:assert variant=="full"
    test=X[offset:];train=X[:offset]
    print('train',train.shape,'test',test.shape,'nnz',X.nnz,flush=True)
    # L2 regularization. Precondition by column scales.
    penalty=np.full(n,32.)
    penalty[:2]=1
    penalty[2+npatterns:]=150
    scale=1/np.sqrt(penalty+.1*np.asarray(train.power(2).sum(axis=0)).ravel())
    def loss(v):
        w=v*scale
        y=train@w
        return np.logaddexp(0,-y).sum()+np.dot(w*penalty,w)/2,(train.T@(-expit(-y))+w*penalty)*scale
    opt=optimize.minimize(loss,np.zeros(n),jac=True,method='L-BFGS-B',options=dict(maxiter=120,ftol=1e-9))
    w=opt.x*scale
    print(opt.message,opt.nit,w[:2])
    for method,y in [('max PDB',test[:,0].toarray().ravel()),('learned',test@w)]:
        print(method,'holdout ranking accuracy (ties 0.5)',round(float(np.mean((y>0)+.5*(y==0))),6))
    # Quantize to scores, never lower bounds. Each tile interaction has 8 rotations/reflections.
    q=np.rint(w*1024).astype(int)
    with open(out,'w') as f:
        print(*q[:2],file=f)
        table=q[2+npatterns+tile]
        for row in table.reshape(25,25):print(*row,file=f)
        for row in q[2+patterns].reshape(100,100):print(*row,file=f)
    print('quantized',np.mean(((test@q)>0)+.5*((test@q)==0)))
if __name__=='__main__':fit(*sys.argv[1:])
