from paired import sample
from stats import audit,st,random,math
from pathlib import Path
import sys,csv
for w in (6,7):
    boards,g=audit('paired',w)
    refs={i:d for i,d,b in sample(w,42,0)}
    assert boards=={i:b for i,d,b in sample(w,42,0)}
    print('reference',len(refs),st.mean(refs.values()))
    for label,records in g.items():
        assert set(records)==set(refs)
        print(label,'mean expanded',round(st.mean(int(r['expanded']) for r in records.values())),'late',sum(float(r['seconds'])>5 for r in records.values()))
    def valid(r):return int(r['length'])>=0 and float(r['seconds'])<=5
    for label,ref in [(m,refs)for m in g]+[(key,{i:int(r['length'])for i,r in g[old].items() if valid(r)})for key,old in [('a0','o1'),('n1','o1'),('n1','a0')]]:
        pairs=[(ref[i],int(r['length']))for i,r in g[label].items()if i in ref and valid(r)]
        delta=[a-b for a,b in pairs]
        rng=random.Random(844)
        boot=sorted(sum(rng.choices(delta,k=len(delta)))/len(delta)for _ in range(10000))
        print(label,'pairs',len(pairs),'ref',st.mean(a for a,b in pairs),'ours',st.mean(b for a,b in pairs),'W/T/L',sum(x>0 for x in delta),delta.count(0),sum(x<0 for x in delta),'relative reduction %',100*sum(delta)/sum(a for a,b in pairs),'saved CI',boot[249],boot[9749])
    with open(f'paired/compare{w}.csv','w')as f:
        print('id,public_length,v2,v3,incremental_only',file=f)
        for i,d in refs.items():print(i,d,g['o1'][i]['length'],g['n1'][i]['length'],g['a0'][i]['length'],sep=',',file=f)
