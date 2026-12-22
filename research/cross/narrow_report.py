"""Replay 44 x 216 probes. Price candidate sets with and without a worst-gap constraint."""
from narrow_inputs import subset
from calib_report import base,parts,opt,dump,replay
from scipy.optimize import milp,LinearConstraint,Bounds
import numpy as np
import csv,sys,itertools,collections
cases={i:(u,b) for i,u,*b in subset()}
public={i for i in cases if i<=496}
korf=set(cases)-public
assert len(public)==35 and len(korf)==9
spec=list(itertools.product((512,1024,1536),(0,1,2,3,4,8),[(0,k)for k in [8,12,16,20,24,32]]+[(f,0)for f in [-2,-4,-6,2,4,6]]))
keys=[(m,f,p,w)for w,m,(f,p)in spec]
def key(r):return tuple(int(r[k])for k in ('variant','first','period','width'))
def path(w):return base/f'narrow_{w}.csv'
if len(sys.argv)>1:
    by_key={}
    for f in sys.argv[1:]:
        for r in csv.DictReader(open(f)):
            k=(key(r),int(r['case']))
            assert k not in by_key
            by_key[k]=r
    assert len(by_key)==216*44
    for w in (512,1024,1536):
        dump([by_key[k,i]for k in keys if k[3]==w for i in cases],path(w))
def read(paths,group):
    results=collections.defaultdict(dict)
    for file in paths:
        for r in csv.DictReader(open(file)):
            i=int(r['case']);u,b=cases[i]
            assert i in group and u==int(r['upper']) and float(r['seconds'])>0
            length=u
            if r['path']:
                replay(b,r['path']);length=len(r['path'])
                assert opt[i]<=length<u and (length-opt[i])%2==0
            v=results[key(r)]
            assert i not in v or v[i]==length
            v[i]=length
    assert all(set(v)==group for v in results.values())
    return dict(results)
def cost(k):return k[3]/2048*(1.25 if k[0]>=6 else .85 if k[0]>=3 else 1)
def hits(data,group):return {i for i in group if any(v.get(i)==opt[i]for v in data.values())}
def design(data,target,ktarget=0):
    # Every chosen solution must also reduce all public gaps to at most two.
    ix=sorted(public|korf)
    ks=sorted(data)
    m=len(ks);n=len(ix)
    hit=np.array([[v.get(i)==opt[i]for i in ix]for v in (data[k]for k in ks)],dtype=float).T
    A=np.vstack([np.hstack([hit,-np.eye(n)]),
                  [0]*m+[1]*35+[0]*9,[0]*m+[0]*35+[1]*9])
    lb=[0]*n+[target,ktarget]
    for i in sorted(public):
        if cases[i][0]-opt[i]>2:
            A=np.vstack([A,[int(data[k][i]-opt[i]<=2) for k in ks]+[0]*n])
            lb.append(1)
    c=np.array([cost(k) for k in ks]+[0]*n)
    sol=milp(c,integrality=np.ones(m+n),bounds=Bounds(0,1),constraints=LinearConstraint(A,lb,np.inf),options={'mip_rel_gap':0.0})
    if not sol.success:
        assert sol.status==2
        return
    chosen={k:data[k]for k,t in zip(ks,sol.x[:m]) if t>.5}
    print('cover',target,ktarget,'cost',round(sol.fun,4),'miss',sorted(public-hits(chosen,public)),sorted(korf-hits(chosen,korf)),'passes',list(chosen))
    return chosen
if __name__=='__main__':
    small=read([path(w)for w in (512,1024,1536)],set(cases))
    assert set(small)==set(keys)
    original=read([base/(name+'.csv') for name,count in parts],public)
    combined={**original,**small}
    for k,d in [('narrow',small),('combined',combined)]:
        print(k,len(d),'miss',sorted(public-hits(d,public)),sorted(korf-hits(d,korf)))
    for d in [original,combined]:
        print('number of options',len(d))
        for j in range(29,36):
            if not design(d,j):break
    # Korf contributions of previously untested wide passes are not credited.
    for j in (31,32):
        design(combined,j,len(hits(small,korf)))
