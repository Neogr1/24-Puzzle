"""Fit a small order-only residual estimator, never an admissible bound."""
import argparse,csv,json,math,itertools
from pathlib import Path
from bisect import bisect_left
FEATURES=['md','lc','h','pdb_min','pdb_max','pdb_spread','res_min','res_max','res_sum','res_nonzero','misplaced','blank_dist']

def read(path):
    out=[];seen=set()
    with open(path,newline='') as f:
        for r in csv.DictReader(f):
            b=tuple(int(r[f't{i}']) for i in range(25));d=int(r['distance']);x=[float(r[k]) for k in FEATURES]
            if sorted(b)!=list(range(25)) or b in seen or not all(map(math.isfinite,x)) or x[2]>d or (d-int(x[2]))%2: raise ValueError('invalid or duplicate labeled feature row')
            seen.add(b);out.append((b,d,x))
    if not out: raise ValueError('empty dataset')
    return out

def lc_fixture(src,dst):
    # Explicitly NOT real PDB features. Reproduce the CPU-only LC pilot.
    with open(src,newline='') as f,open(dst,'w',newline='') as g:
        r=csv.DictReader(f);w=csv.writer(g);w.writerow(['distance']+[f't{i}' for i in range(25)]+FEATURES)
        for row in r:
            b=[int(row[f't{i}']) for i in range(25)];md=sum(abs(i//5-t//5)+abs(i%5-t%5) for i,t in enumerate(b) if t!=24);lc=md
            for axis in range(2):
                for line in range(5):
                    lis=[];n=0
                    for j in range(5):
                        t=b[j*5+line if axis else line*5+j]
                        if t==24 or (t%5 if axis else t//5)!=line:continue
                        x=t//5 if axis else t%5;k=bisect_left(lis,x);n+=1
                        if k==len(lis):lis.append(x)
                        else:lis[k]=x
                    lc+=2*(n-len(lis))
            z=b.index(24);w.writerow([row['distance']]+b+[md,lc,lc,md,md,0,0,0,0,0,sum(i!=t and t!=24 for i,t in enumerate(b)),8-z//5-z%5])

def fit(rows,lam):
    n=len(rows);p=len(FEATURES);mu=[sum(r[2][i] for r in rows)/n for i in range(p)];sd=[max(1e-9,math.sqrt(sum((r[2][i]-mu[i])**2 for r in rows)/n)) for i in range(p)]
    a=[[0.]*(p+2) for _ in range(p+1)]
    for _,d,x in rows:
        v=[1.]+[(z-m)/s for z,m,s in zip(x,mu,sd)];y=d-x[2]
        for i in range(p+1):
            for j in range(p+1): a[i][j]+=v[i]*v[j]
            a[i][-1]+=v[i]*y
    for i in range(1,p+1): a[i][i]+=lam*n
    for i in range(p+1):
        k=max(range(i,p+1),key=lambda j:abs(a[j][i]));a[i],a[k]=a[k],a[i];q=a[i][i]
        if abs(q)<1e-12: raise ValueError('singular fit')
        a[i]=[v/q for v in a[i]]
        for j in range(p+1):
            if j!=i:
                q=a[j][i];a[j]=[v-q*w for v,w in zip(a[j],a[i])]
    return {'lambda':lam,'mean':mu,'scale':sd,'weights':[r[-1] for r in a]}

def predict(x,m):
    if m is None:return x[2]
    w=m['weights'];return x[2]+max(0.,w[0]+sum(a*(v-u)/s for a,v,u,s in zip(w[1:],x,m['mean'],m['scale'])))

def metrics(rows,m):
    errors=[predict(x,m)-d for _,d,x in rows];n=len(errors)
    hard=[e for e,(_,d,x) in zip(errors,rows) if d>=60]
    return {'n':n,'mae':sum(map(abs,errors))/n,'rmse':math.sqrt(sum(e*e for e in errors)/n),'bias':sum(errors)/n,'over':sum(e>1e-8 for e in errors),'hard60_n':len(hard),'hard60_mae':sum(map(abs,hard))/len(hard) if hard else None}

def sibling_metrics(rows,m):
    # Only known exact siblings in this split; not an unbiased search sample.
    states={b:(d,x) for b,d,x in rows};n=ties=good=0
    for b,d,x in rows:
        z=b.index(24);child=[]
        for p in range(25):
            if abs(p//5-z//5)+abs(p%5-z%5)!=1:continue
            c=list(b);c[z],c[p]=c[p],c[z];c=tuple(c)
            if c in states:child.append(states[c])
        for (da,xa),(db,xb) in itertools.combinations(child,2):
            if da==db or xa[2]!=xb[2]:continue
            n+=1;delta=(predict(xa,m)-predict(xb,m))*(da-db);ties+=abs(delta)<1e-8;good+=delta>1e-8
    return {'pairs':n,'correct':good,'ties':ties,'wrong':n-good-ties,'tie_adjusted_accuracy':(good+.5*ties)/n if n else None}

def run(train,val):
    if {r[0] for r in train}&{r[0] for r in val}:raise ValueError('split overlap')
    candidates=[]
    for lam in (.001,.01,.1,1.):
        m=fit(train,lam);candidates.append((m,metrics(val,m)))
    model,best=min(candidates,key=lambda x:x[1]['mae'])
    return {'feature_names':FEATURES,'baseline_train':metrics(train,None),'baseline_validation':metrics(val,None),'candidates':[{'lambda':m['lambda'],**v} for m,v in candidates],'selected':model,'selected_train':metrics(train,model),'selected_validation':best,'sibling_baseline':sibling_metrics(val,None),'sibling_selected':sibling_metrics(val,model),'test_evaluated':False}

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('train',type=Path);p.add_argument('validation',type=Path);p.add_argument('out',type=Path);p.add_argument('--lc-fixture',action='store_true');a=p.parse_args()
    tr,va=a.train,a.validation
    if a.lc_fixture:
        tr=a.out.with_suffix('.train.csv');va=a.out.with_suffix('.validation.csv');lc_fixture(a.train,tr);lc_fixture(a.validation,va)
    result=run(read(tr),read(va));result['feature_source']='LC fixture, no PDB' if a.lc_fixture else 'PDB feature CSV';a.out.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
