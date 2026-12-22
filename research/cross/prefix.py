"""Post-hoc ablation. Keep arm 25 frozen. Price small inserts before its broad passes."""
from narrow_report import base,read,path,parts,cost,hits,public,korf,opt,cases
from scipy.optimize import milp,LinearConstraint,Bounds
import numpy as np,re
from pathlib import Path
text=Path(__file__).with_name('policy.hpp').read_text().split('Pass compact[]=')[1]
ks=[tuple(map(int,m.split(',')))for m in re.findall(r'{([0-9,-]+)}',text)][:12]
data=read([path(w)for w in (512,1024,1536)],set(cases))
data.update(read([base/(name+'.csv')for name,n in parts],public))
def describe(selection):
    d={k:data[k]for k in selection}
    return len(hits(d,public)),len(hits(d,korf)),round(sum(map(cost,d)),4)
def protect():
    # No new wide passes or change to the release policy.
    options=sorted(k for k in data if k[3]<=1536 and k not in ks)
    c=np.array([cost(k)for k in options])
    for i in (9,10,11,12):print('compact prefix',i,describe(ks[:i]))
    # How many hits can the same insert retain if either of two wide passes is cut short?
    for early,late in [(26,29),(27,30),(28,30),(29,30)]:
        n=len(public)
        A=[];lb=[];m=len(options)
        for b,(stage,goal) in enumerate(((9,early),(10,late))):
            for j,i in enumerate(sorted(public)):
                row=[int(data[k][i]==opt[i])for k in options]+[0]*(2*n)
                row[m+n*b+j]=-1
                A.append(row)
                lb.append(-int(any(data[k][i]==opt[i]for k in ks[:stage])))
            A.append([0]*m+[int(j//n==b)for j in range(2*n)])
            lb.append(goal)
        result=milp(np.r_[c,np.zeros(2*n)],integrality=np.ones(m+2*n),bounds=Bounds(0,1),constraints=LinearConstraint(A,lb,np.inf),options={'mip_rel_gap':0.0})
        if not result.success:
            assert result.status==2
            print('infeasible',early,late);continue
        add=[k for k,v in zip(options,result.x) if v>.5]
        print('insert',early,late,'cost',round(result.fun,4),add,[describe(ks[:i]+add) for i in (9,10,11)])
if __name__=='__main__':protect()
