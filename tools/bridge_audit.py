"""Audit exact-state bridge outputs, including genuinely distinct endpoints."""
import csv,sys,statistics
from score_long_hard import replay
from collections import Counter
def states(board,path):
    a=list(board);z=a.index(24);out=[tuple(a)]
    for c in path:
        j=z+dict(L=-1,R=1,U=-5,D=5)[c]
        if not (0<=j<25 and abs(j//5-z//5)+abs(j%5-z%5)==1):raise ValueError(c)
        a[z],a[j]=a[j],a[z];z=j;out.append(tuple(a))
    if a!=list(range(25)):raise ValueError('end')
    return out
def check(cond,msg):
    if not cond:raise ValueError(msg)
def audit(inp,file,gen,hard):
    data={}
    for line in open(inp):
        i,d,x,y,sec,*b=line.split()
        if (len(x)>int(d))==hard:data[int(i)]=(int(d),x,y,float(sec),tuple(map(int,b)))
    rows=list(csv.DictReader(open(file)))
    got=set();counts=Counter();hit=set();unresolved=set();unique=set();eligible=set();cost=[];different=set()
    for row in rows:
        i=int(row['case'])
        if i not in data:continue
        d,x,y,sec,b=data[i];u=len(x)
        k=int(row['k']);tag=row['policy'];alt=row['alternative']
        if gen and tag=='gen':data[i]=(d,x,alt,float(row['source_seconds']),b);y=alt
        key=(i,tag)
        check(key not in got and d==int(row['ref']) and u==int(row['U']),key);got.add(key)
        check(alt==(x if tag=='AA' else y),key)
        a=states(b,x);c=states(b,y)
        check(len(y)>=d and replay(b,x) and replay(b,y),key)
        if tag=='gen':cost.append(float(row['source_seconds']))
        if tag=='AB':
            if not gen:cost.append(sec)
            different.add(i)
            # Coordinates i and j are aligned at the start and goal respectively.
            for p in range(u-k+1):
                q=p+k;delta=len(y)-u
                if a[p]==c[p] or a[q]==c[q+delta]:continue
                unique.add(i);counts['unique']+=2
                for l,r in ((a[p],c[q+delta]),(c[p],a[q])):
                    md=sum(abs(j//5-r.index(t)//5)+abs(j%5-r.index(t)%5) for j,t in enumerate(l) if t!=24)
                    if md<=k-2:counts['eligible']+=1;eligible.add(i)
        cuts=int(row['cuts']);n=int(row['windows'])
        check(n==(0 if tag=='gen' else u-k+1) and 0<=cuts<=n,key)
        if int(row['success']):
            sol=row['solution']
            check(replay(b,sol) and d<=len(sol)<=u-2,key)
            if tag!='gen':
                p=int(row['offset']);l=x if tag[0]=='A' else y;r=x if tag[1]=='A' else y
                check(0<=p<=u-k and sol==l[:p]+row['bridge']+r[p+k+len(r)-u:],key)
            else:check(sol==y,key)
            hit.add(key)
        if cuts:unresolved.add(key)
        g='cross' if tag in ('AB','BA') else tag
        counts[g]+=n;counts[g+'cut']+=cuts;counts[g+'sec']+=float(row['seconds'])
    for i,(d,x,y,sec,b) in data.items():
        required={'gen' if gen else 'AA'}
        if y!=x and len(y)>=len(x):required.update(('AB','BA','BB'))
        check({t for j,t in got if j==i}==required,i)
    print(file,'hard' if hard else 'control',len(data),'pairs',len(different),'novel cases',len(unique),'md cases',len(eligible),'median source',round(statistics.median(cost),5) if cost else None)
    print(dict(counts),'hit',sorted(hit),'incomplete',len(unresolved))
if __name__=='__main__':
    audit(sys.argv[1],sys.argv[2],int(sys.argv[3]),bool(int(sys.argv[4])))
