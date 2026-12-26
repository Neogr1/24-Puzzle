from bench10 import *
for name in ('speed','clean'):
    rows=list(csv.DictReader(open(name+'.csv')))
    ids=sorted(set(int(r['case'])for r in rows))
    pairs=[tuple(sum(float(r['seconds'])for r in rows if int(r['case'])==i and r['kernel']==k)for k in ('plain','tag'))for i in ids]
    def ratio(p):
        a,b=zip(*p)
        return sum(a)/sum(b)
    rng=random.Random(92120)
    samples=sorted(ratio(rng.choices(pairs,k=len(pairs))) for _ in range(10000))
    print(name,len(ids),ratio(pairs),samples[249],samples[9749],'faster cases',sum(a>b for a,b in pairs),'median paired',st.median(a/b for a,b in pairs))
    print('expanded',sum(int(r['expanded'])for r in rows if r['kernel']=='tag'))
