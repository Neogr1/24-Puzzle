"""A post-hoc development comparison. Uses no new boards from the 144-run comparison."""
from analyze import *
from prepare import random
def second():
    d,_=data()
    boards=[i for i in sorted(d) if i<50000]+[60002,71019]+list(range(74000,74014))
    random.Random(771024).shuffle(boards)
    assert len(set(boards))==64
    groups2={'E':boards[:32],'F':boards[32:]}
    if 'prep' in sys.argv:
        for g,ids in groups2.items():
            with open('batch'+g+'.in','w') as f:
                for i in ids:print(i,-1,*d[i][0],file=f)
        return
    models={}
    for t in ('control','late','leanlate'):
        m={i:r for g,ids in groups2.items()for i,r in timed(t+g,d,ids).items()}
        models[t]=m
        print('posthoc',t,len(m),'peak sec',max(float(v['seconds'])for v in m.values()),'max KiB',max(int(v['rss_kib'])for v in m.values()))
        for name in ('public','residual','focus','md90'):
            a=[i for i in m if d[i][2]==name]
            lengths=[len(m[i]['path'])for i in a]
            print(name,len(a),sum(lengths),'matches or better',sum(l<=d[i][1]for i,l in zip(a,lengths))if name!='md90'else 'NA')
        print('351 and 71019',len(m[351]['path']),len(m[71019]['path']))
        if t!='control':
            diff={i:len(models['control'][i]['path'])-len(m[i]['path'])for i in m}
            print(t,'wins, ties, losses',sum(x>0 for x in diff.values()),sum(x==0 for x in diff.values()),sum(x<0 for x in diff.values()),'saved',sum(diff.values()),sorted((i,x)for i,x in diff.items()if x))
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    second()
