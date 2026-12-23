"""Shared retrospective upper bounds, not labels or best-of-runs model results."""
from measure import dest,root,csv
from pilot import rows,check,kind
from paired import corpus
prior=root/'benchmarks/relative_transfer'
inputs={i:b for i,k,*b in corpus()}
pilot={i:b for i,k,*b in rows()}
assert all(inputs[2000+i]==b for i,b in pilot.items())
samples={}
# all runs are validated independently before pooling
for folder,prefix,arms in [(prior,'pilot',[12,23,25]),(prior,'compare',[25,26]),(prior,'staged',[25,27]),(dest,'paired',[25,28]),(dest,'reserve',[25,29])]:
    records={i:{}for i in pilot}
    for a in arms:
        for r in csv.DictReader(open(folder/f'{prefix}_{a}.csv')):
            i=int(r['case'])-(0 if prefix=='pilot' else 2000)
            if i not in pilot:continue
            assert a==int(r['mode']) and a not in records[i]
            from score import replay
            replay(pilot[i],r['path'])
            records[i][a]=len(r['path'])
        samples[prefix,a]={i:p[a] for i,p in records.items()}
best={i:min(v[i] for v in samples.values()) for i in pilot}
for group in ['uniform','walk80','walk300']:
    ix=[i for i in pilot if kind(i)==group]
    print(group,len(ix))
    for name,v in samples.items():
        err=[v[i]-best[i]for i in ix]
        print(*name,err.count(0),sum(err),max(err))
    unresolved=[i for i in ix if min(v[i]for (n,a),v in samples.items()if a not in [12,27])>best[i]]
    print('all 5s outputs longer',len(unresolved),unresolved)
