from analyze import *
from prepare import random,md,db,rows,newboards
def hold():
    d,_=data();d.update(test_set(d))
    used={v[0] for v in d.values()}|{b for _,b,_ in rows}|{b for b,_ in newboards().values()}|{v[0] for v in db.values()}
    for line in open('benchmarks/deepcubea496.txt'):
        if line.strip() and not line.startswith('#'):used.add(tuple(map(int,line.split()[2:])))
    rnd=random.Random(563012470)
    ids=list(range(91000,91064))
    for j,i in enumerate(ids):
        while True:
            b=list(range(25));rnd.shuffle(b)
            if tuple(b)in used or (j>=32 and md(b)<90):continue
            if sum(x>y for m,x in enumerate(b)if x<24 for y in b[m+1:])%2==0:break
        used.add(tuple(b))
        d[i]=(tuple(b),None,'uniform' if j<32 else 'md90')
    allrows=[{},{}]
    for j,t in enumerate('GH'):
        group=ids[j::2];rnd.shuffle(group)
        if 'prep' in sys.argv:
            with open('batch'+t+'.in','w')as f:
                for i in group: print(i,-1,*d[i][0],file=f)
        else:
            for model,tag in zip(allrows,['control','leanlate']):model.update(timed(tag+t,d,group))
    if 'prep' not in sys.argv:
        print('new second test')
        compare(d,*allrows)
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    hold()
