from analyze import *
def repeats():
    d,_=data()
    public=[i for i in d if d[i][2]=='public']
    cases=public+[71019,10043,20227,60002]
    for t,offset in [('C',0),('D',5)]:
        ids=cases[offset:]+cases[:offset]
        if 'prep' in sys.argv:
            with open('batch'+t+'.in','w') as f:
                for k in ids:print(k,-1,*d[k][0],file=f)
            continue
        for name in ['ref','trial']:
            a=timed(name+t,d,ids)
            print(name+t,'missed public',[(i,len(a[i]['path']))for i in public if len(a[i]['path'])!=d[i][1]],'351/71019',len(a[351]['path']),len(a[71019]['path']),'max seconds',max(float(r['seconds'])for r in a.values()),'peak KiB',max(int(r['rss_kib'])for r in a.values()))
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    repeats()
