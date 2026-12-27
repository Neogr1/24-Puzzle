from bench import *
def audit(name,tag,arms,budget=None,sub=False):
    b=source(tag)
    if sub:b=dict(list(b.items())[:24])
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*len(arms) and {(int(r['case']),int(r['model']))for r in rows}=={(i,a)for i in b for a in arms}
    for r in rows:
        i=int(r['case'])
        assert len(r['path'])==int(r['length'])
        if 'public' in r:assert int(r['public'])==refs.get(i,-1)
        if budget:assert int(r['expanded'])==budget,(i,r['expanded'])
        else:assert float(r['seconds'])<5
        check(b[i],r['path'],7)
    print(name,len(rows),'paths ok')
    if not sub and len(arms)<=4:
        for label,ids in [('all',b),('public',[i for i in b if i<1000]),('uniform',[i for i in b if i>=1000])]:
            cols=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a and int(r['case']) in ids}for a in arms]
            for a,col in zip(arms[1:],cols[1:]):report(cols[0],col,label+' vs '+str(a))
            if label=='public' and not budget:report({i:refs[i]for i in ids},cols[-1],'DeepCubeA')
    for m in arms:
        rr=[r for r in rows if int(r['model'])==m]
        print('arm',m,'nodes',sum(int(r['expanded'])for r in rr),'max sec/KiB',max(float(r['seconds'])for r in rr),max(int(r['rss_kib'])for r in rr))
sets=[set(map(tuple,source(k).values()))for k in ['dev','test','confirm','final','fresh']]
assert len(set.union(*sets))==sum(map(len,sets))
audit('branch','dev',[0,1,3,4,5,6,7,8,11,21],1500000)
audit('rank','dev',[0,31,32,33,34,35,36,37,61,62,64,66],1500000)
audit('tune','test',[0,31,34,36,37,137,1037,2037,3037,4037],2100000)
audit('throughput','confirm',[0,1],sub=True)
audit('alloc','test',[0,2,4,6,23,33,44,54,64,74,84,94,104],1800000)
audit('confirm','confirm',[0,104],3000000)
audit('final','final',[0,5,104])
audit('matched','final',[0,104],3000000)
rr=list(csv.DictReader(open('final.csv')))
for k in [5,104]:
    a={int(r['case']):int(r['length'])for r in rr if int(r['model'])==k}
    if k==5:
        report({i:refs[i]for i in a if i<1000},{i:a[i]for i in a if i<1000},'fast vs DeepCubeA')
        fast=a
    else:report(fast,a,'effect of adding learned controller to fast')
