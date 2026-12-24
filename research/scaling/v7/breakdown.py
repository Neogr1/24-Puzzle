from stats6 import *
for group in ('split11','uniform'):
    data=list(csv.DictReader(open(group+'/out7.csv')))
    a,b=[{int(r['case']):int(r['length'])for r in data if r['model']==i}for i in ['0','1']]
    lb={int(r['case']):int(r['lower'])for r in data}
    print(group,'mean lower',round(st.mean(lb.values()),3),'range',min(lb.values()),max(lb.values()))
    for lo,hi in [(0,200),(200,220),(220,1000)]:
        ids=[i for i in a if lo<=lb[i]<hi]
        if ids:print(lo,hi,len(ids),'v6-v7',round(st.mean(a[i]-b[i]for i in ids),3))
