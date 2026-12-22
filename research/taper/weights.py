from measure import rows,replay,dest,csv,sys
def audit(paths):
    cases={i:(u,b[:-5],b[-5])for i,u,*b in rows()}
    target=dest/'strength.csv'
    data={}
    for f in paths or [target]:
        for r in csv.DictReader(open(f)):
            i,w,p,g=key=tuple(int(r[k])for k in ('case','width','weight','lag'))
            assert key not in data
            u,b,t=cases[i]
            if r['path']:
                replay(b,r['path'])
                assert len(r['path'])==u-2
            data[key]=r
    widths=[1024,2048,3072,4096,6144,8192]
    weights=[0,300,600,900,1400,2100,3200,4800,7200,10800]
    assert set(data)=={(i,w,p,g)for i,(u,b,t) in cases.items() for w in widths for p in weights for g in ([1,3] if t==8 else [1,2])}
    if paths:
        with open(target,'w') as f:
            wr=csv.DictWriter(f,list(next(iter(data.values()))),lineterminator='\n')
            wr.writeheader();wr.writerows(data[k]for k in sorted(data))
    for i in cases:
        successes=[(w,p,g)for (j,w,p,g),r in data.items()if j==i and r['path']]
        print(i,len(successes),'minimum',min(successes,default=None),'best unpenalized',min([w for w,p,g in successes if not p],default=None))
if __name__=='__main__':audit(sys.argv[1:])
