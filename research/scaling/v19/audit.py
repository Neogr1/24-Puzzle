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
audit('screen','dev',[0,2,4,8,11,12,14,22,24,32,34,42,44],1500000)
audit('border','dev',[0,21,51,52,54,61,62,64,71,72,74,81,82],1500000)
def reference(name):
    return {r['case']:r['path'] for r in csv.DictReader(open(name+'.csv'))if r['model']=='0'}
assert reference('screen')==reference('border')
audit('tune','test',[0,32,61,72,232,261,272,281],2500000)
audit('confirm','confirm',[0,72],3000000,True)
audit('margin','dev',[0,16,23,26,33,36,46,56],1500000)
assert reference('margin')==reference('screen')
audit('matched','final',[0,72],3000000,True)
audit('final','final',[0,72],0,True)
