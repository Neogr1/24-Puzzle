from bench import *
for name in ['matched','final']:
    raw=list(csv.DictReader(open(name+'.csv')))
    a,b=[{int(r['case']):int(r['length'])for r in raw if r['model']==k}for k in ('0','31')]
    diffs=[a[i]-b[i]for i in a]
    saved=sum(max(d,0)for d in diffs)
    print(name,'total',sum(a.values()),'gains',saved,'losses',saved-sum(diffs),'wins',sum(d>0 for d in diffs))
    print('perfect selection mean',round((sum(a.values())-saved)/len(a),5),'rate',round(100*saved/sum(a.values()),4),'need even savings',math.ceil(sum(a.values())/200)*2)
