from bench import *
rows=list(csv.DictReader(open('perf.csv')))
b=source('dev')
assert len(rows)==144
time={}
for i in b:
    rr=[r for r in rows if int(r['case'])==i]
    assert len({r['path']for r in rr})==1
    assert {(r['model'],int(r['trial']))for r in rr}=={(a,k)for a in ('base','moves','fast')for k in range(2)}
    for r in rr:
        assert int(r['expanded'])==1500000 and len(r['path'])==int(r['length'])
        check(b[i],r['path'],7)
        k=(r['model'],i);time[k]=time.get(k,0)+float(r['seconds'])
rng=random.Random(3601)
for mode in ['moves','fast']:
    def ratio(ids):
        return sum(time['base',i] for i in ids)/sum(time[mode,i]for i in ids)
    q=sorted(ratio(rng.choices(list(b),k=len(b)))for _ in range(10000))
    print(mode,ratio(b),q[249],q[9749],sum(ratio([i])>1 for i in b))
