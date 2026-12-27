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
audit('screen','dev',[0,1,2,4,12,14,22,24,31,32,34,36],1500000)
audit('tune','test',[0,14,31,32,132,232],2500000)
audit('spread','dev',[0,2,6,12,16,22,26,32,36,42,46],1500000)
audit('refine','test',[0,14,16,18,116,216],2500000)
audit('turn','dev',[0,3,6,9,12,14,18,22,24,28,34],1500000)
def paths(file):
    return {r['case']:r['path']for r in csv.DictReader(open(file+'.csv'))if r['model']=='0'}
assert paths('spread')==paths('screen')==paths('turn')
assert paths('tune')==paths('refine')
audit('confirm','confirm',[0,31],3000000,True)
audit('pool','dev',[0,10,12,15,20,22,25,32,42,45,52],1500000)
assert paths('pool')==paths('screen')
audit('matched','final',[0,31],3000000,True)
audit('final','final',[0,31],0,True)
