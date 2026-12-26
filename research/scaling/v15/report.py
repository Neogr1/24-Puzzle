import csv,statistics as st,random
rows=list(csv.DictReader(open('perf.csv')))
times={}
for r in rows:
 k=(int(r['case']),r['model'])
 times[k]=times.get(k,0)+float(r['seconds'])
rng=random.Random(385)
ids=sorted(set(i for i,a in times))
for name in ['core','cache']:
    def speed(sub):
        return sum(times[i,'base']for i in sub)/sum(times[i,name]for i in sub)
    q=sorted(speed(rng.choices(ids,k=len(ids)))for _ in range(10000))
    print(name,len(ids),speed(ids),q[249],q[9749],'time saved',1-1/speed(ids),'faster',sum(speed([i])>1 for i in ids))
