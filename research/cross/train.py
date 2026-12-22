"""Pairs up to Manhattan distance two. The first 40 pairs match the adjacency model."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'rank'))
import fit
from fit import np,sparse,optimize,expit,transform
edges=np.array([(i,j) for i in range(25) for j in [i+1,i+5] if j<25 and (j==i+5 or i%5<4)])
extras=[(i,j) for i in range(25) for j in range(i+1,25) if abs(i//5-j//5)+abs(i%5-j%5)==2]
edges=np.vstack([edges,extras])
assert len(edges)==102
def edge_map():
    e,a,c=np.indices((102,26,26))
    label=(e*26+a)*26+c
    pair=np.full((25,25),-1)
    pair[edges[:,0],edges[:,1]]=np.arange(102)
    for s in range(8):
        def f(v):return np.where(v==25,25,transform(v,5,s))
        x,y=f(edges[e,0]),f(edges[e,1])
        ix=pair[np.minimum(x,y),np.maximum(x,y)]
        assert ix.min()>=0
        u,v=f(a),f(c)
        key=(ix*26+np.where(x<y,u,v))*26+np.where(x<y,v,u)
        label=np.minimum(label,key)
    return np.unique(label,return_inverse=True)[1].reshape(label.shape).astype('i')
M=edge_map()
N=fit.n+int(M.max())+1
def encode(x):
    base=fit.encode(x)
    z=x[:,0];b=x[:,3:].copy()
    i=np.arange(len(b))
    d=np.empty_like(b)
    d[i[:,None],b]=np.arange(25)
    d[i,b[i,z]]=25
    b[i,z]=25
    def get(v):return M[np.arange(102),v[:,edges[:,0]],v[:,edges[:,1]]]
    cols=np.column_stack([get(b),get(d)]).reshape(-1,408)
    values=np.ones(cols.shape)
    values[:,:204]=-1
    out=sparse.csr_matrix((values.ravel(),cols.ravel(),np.arange(0,cols.size+1,408,dtype='i')),shape=(len(cols),N-fit.n))
    out.sum_duplicates();out.eliminate_zeros()
    return sparse.hstack([base,out],format='csr')
def write(w,out):
    with open(out,'w') as f:
        print(*w[:2],file=f)
        for row in w[2+fit.npatterns+fit.tile].reshape(25,25):print(*row,file=f)
        for row in w[2+fit.patterns].reshape(100,100):print(*row,file=f)
        for row in w[fit.n+M].reshape(102,-1):print(*row,file=f)
def read(p):
    v=np.fromstring(open(p).read(),dtype=int,sep=' ')
    w=np.zeros(N,dtype=np.int32)
    w[:2]=v[:2];w[2+fit.npatterns+fit.tile]=v[2:627];w[2+fit.patterns]=v[627:10627]
    if len(v)>10627:w[fit.n+M.ravel()[:len(v)-10627]]=v[10627:]
    return w
def train(src,out):
    data=np.fromfile(src,dtype=np.uint8).reshape(-1,28)
    assert len(data)==720000
    X=sparse.vstack([encode(x) for x in np.array_split(data,72)],format='csr')
    test=X[324000:];T=X[:324000];del X
    print(T.shape,T.nnz,flush=True)
    penalty=np.full(N,120.)
    penalty[fit.n+M[40:].ravel()]=160
    penalty[:2]=1;penalty[2:2+fit.npatterns]=32;penalty[2+fit.npatterns:fit.n]=150
    scale=1/np.sqrt(penalty+.1*np.asarray(T.power(2).sum(axis=0)).ravel())
    def loss(v):
        w=v*scale
        y=T@w
        return np.logaddexp(0,-y).sum()+np.dot(w*penalty,w)/2,(T.T@(-expit(-y))+w*penalty)*scale
    opt=optimize.minimize(loss,read('research/neighbors/edges.txt')/1024/scale,jac=True,method='L-BFGS-B',options=dict(maxiter=84,ftol=1e-9))
    print(opt.message,opt.nit)
    q=np.rint(opt.x*scale*1024).astype(int)
    write(q,out)
    assert np.array_equal(q,read(out))
    for p in ['research/rank/weights.txt','research/neighbors/edges.txt',out]:
        y=test@read(p)
        print(p,round(float(np.mean((y>0)+.5*(y==0))),6))
if __name__=='__main__':train(*sys.argv[1:])
