from bench import *
def audit(name,tag,arms,budget=0,verbose=False):
    b=source(tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*len(arms) and {(int(r['case']),int(r['model']))for r in rows}=={(i,a)for i in b for a in arms}
    for r in rows:
        i=int(r['case'])
        assert len(r['path'])==int(r['length']) and int(r['public'])==refs.get(i,-1)
        if budget:assert int(r['expanded'])==budget,(i,r['expanded'])
        else:assert float(r['seconds'])<5
        check(b[i],r['path'],7)
    print(name,len(rows),'paths ok')
    if verbose:
        for label,ids in [('all',b),('public',[i for i in b if i<1000]),('uniform',[i for i in b if i>=1000])]:
            cols=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a and int(r['case']) in ids}for a in arms]
            for a,col in zip(arms[1:],cols[1:]):
                report(cols[0],col,label+' vs '+str(a))
                if label=='all':
                    ds=[cols[0][i]-col[i]for i in ids]
                    print('total saved',sum(ds),'win rate',sum(d>0 for d in ds)/len(ds),'shorter',sum(ds)>0)
                    if not budget:
                        print('meets timed targets',100*sum(ds)>=sum(cols[0].values()) and sum(d>0 for d in ds)>=36)
                if label=='public' and not budget:report({i:refs[i]for i in ids},col,'DeepCubeA vs '+str(a))
        for m in arms:
            rr=[r for r in rows if int(r['model'])==m]
            print('arm',m,'nodes',sum(int(r['expanded'])for r in rr),'max sec/KiB',max(float(r['seconds'])for r in rr),max(int(r['rss_kib'])for r in rr))
audit('screen','dev',[0,9,1,3,5,11,13,21,31,41,51,61,71],1500000)
audit('tune','test',[0,1,2,3,4,9,41],2500000)
audit('probe','dev',[0,1,2,3,4,5,6,11,15,21,25],1500000)
audit('ablate','confirm',[0,1,2,3],3000000,True)
audit('equivalent','dev',[0,3],1500000)
original={(r['case'],r['model']):r['path']for r in csv.DictReader(open('screen.csv'))}
for r in csv.DictReader(open('equivalent.csv')):
    assert original[r['case'],r['model']]==r['path']
print('release and development paths identical')
audit('matched','final',[0,3],3000000,True)
audit('final','final',[0,3],0,True)
