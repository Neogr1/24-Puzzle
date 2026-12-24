from test import sample,st,audit,csv,Path,sys
import random,math
def compare(ref,values,label):
    pairs=[(ref[i],v)for i,v in values.items()if i in ref]
    diff=[a-b for a,b in pairs];rng=random.Random(871)
    wins=sum(d>0 for d in diff);losses=sum(d<0 for d in diff);n=wins+losses
    boots=sorted(st.mean(rng.choices(diff,k=len(diff)))for _ in range(10000))
    p=min(1,2*sum(math.comb(n,i)for i in range(min(wins,losses)+1))/2**n)
    print(label,len(diff), 'W/T/L',wins,diff.count(0),losses,'saved %.3f, change %+.3f%%, CI [%.3f,%.3f], sign p %.5g'%(st.mean(diff),-100*sum(diff)/sum(a for a,b in pairs),boots[249],boots[9749],p))
for w in [6,7]:
    rows=sample(w,42,0)
    refs={i:d for i,d,b in rows}
    boards,g=audit('test',w)
    assert boards=={i:b for i,d,b in rows}
    print(w,'reference mean',st.mean(refs.values()))
    assert set(g)=={'b1','m1','p0'}
    runs={}
    for m,r in g.items():
        assert set(r)==set(refs)
        runs[m]={i:int(v['length'])for i,v in r.items() if float(v['seconds'])<=5 and int(v['length'])>=0}
        print(m,'valid',len(runs[m]),'mean expanded',round(st.mean(int(v['expanded'])for v in r.values())))
        compare(refs,runs[m],m+' vs public')
    compare(runs['b1'],runs['p0'],'no weights vs v3')
    compare(runs['b1'],runs['m1'],'v4 vs v3')
    compare(runs['p0'],runs['m1'],'v4 vs no weights')
    with open(f'compare{w}.csv','w') as f:
        print('index,public,v3,plain,v4',file=f)
        for i,d in refs.items():print(i,d,*(runs[m].get(i,-1)for m in ('b1','p0','m1')),sep=',',file=f)
