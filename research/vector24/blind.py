"""Only start states are given to the solvers, never the reference lengths."""
import random
from prep import R,dev,play,data,test_set,db,rows,newboards,md,csv
def sample():
    d,_=data()
    d.update(test_set(d))
    used={v[0] for v in d.values()}|{b for _,b,_ in rows}|{b for b,_ in newboards().values()}|{v[0] for v in db.values()}
    for t in 'GH':
        for row in csv.DictReader((R.parent/'fork24'/('control'+t+'.csv')).open()):
            used.add(play(row['path']))
    for line in open('benchmarks/deepcubea496.txt'):
        if line.strip() and not line.startswith('#'):used.add(tuple(map(int,line.split()[2:])))
    rng=random.Random(729401537)
    def draw(w):
        b=list(range(25))
        if w==0:
            rng.shuffle(b)
            if sum(x>y for j,x in enumerate(b) if x!=24 for y in b[j+1:])%2:return None
        else:
            z=24
            prev=-1
            for _ in range(w):
                q=rng.choice([p for p in (z-1,z+1,z-5,z+5) if 0<=p<25 and p!=prev and abs(p%5-z%5)+abs(p//5-z//5)==1])
                b[q],b[z]=b[z],b[q]
                prev,z=z,q
        return tuple(b)
    result=dev()
    for name,start,n,w in [('uniform',101000,64,0),('walk80',102000,32,80),('walk300',103000,32,300),('md96',104000,64,0)]:
        for i in range(start,start+n):
            while True:
                b=draw(w)
                if b and b not in used and (name!='md96' or md(b)>=96):break
            used.add(b)
            result[i]=(b,w or None,name)
    out={'A':[],'B':[]}
    for name in ('public','residual','uniform','walk80','walk300','md96'):
        ids=sorted(i for i,v in result.items() if v[2]==name)
        rng.shuffle(ids)
        for j,t in enumerate('AB'):out[t]+=ids[j::2]
    for group in out.values():
        assert len(group)==120
        rng.shuffle(group)
    result[71019]=d[71019]
    ids=sorted(i for i,v in result.items() if v[2]=='public')+[71019,10043,20174,40411]
    out.update(C=ids,D=ids[5:]+ids[:5])
    return result,out
if __name__=='__main__':
    d,g=sample()
    for t,ids in g.items():
        with open('vector'+t+'.in','w')as f:
            for i in ids:print(i,-1,*d[i][0],file=f)
