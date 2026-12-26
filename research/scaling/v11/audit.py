from compare import *
for name,models,n in [('compact',['old','tiny'],36),('delayed',['old','late'],36),('measured',['orig','slim','skip'],64),('fused',['skip','fuse','mini'],64)]:
    print(name)
    audit(name,models,n)
    data=list(csv.DictReader(open(name+'.csv')))
    for model in models[1:]:
        pair=[{int(r['case']):float(r['seconds']) for r in data if r['kernel']==m}for m in (models[0],model)]
        x,y=pair
        rng=random.Random(551)
        samples=[]
        for k in range(10000):
            ids=rng.choices(sorted(x),k=len(x))
            samples.append(sum(y[i] for i in ids)/sum(x[i]for i in ids))
        samples.sort()
        print(model,'time ratio',round(sum(y.values())/sum(x.values()),4),'95% percentile CI',round(samples[249],4),round(samples[9749],4))
