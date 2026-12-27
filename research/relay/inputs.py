import random
from pathlib import Path
import sys
R=Path(__file__).resolve().parent
sys.path.insert(0,str(R.parent/'recover24'))
from cases import db,rows,public
from fresh import newboards

def md(b):
    return sum(abs(i//5-t//5)+abs(i%5-t%5) for i,t in enumerate(b) if t!=24)

def inputs():
    prev=newboards()
    used=set(b for _,b,_ in rows)|{b for b,_ in prev.values()}|{b for b,_,_ in db.values()}
    for line in open('benchmarks/deepcubea496.txt'):
        if line.strip() and not line.startswith('#'):used.add(tuple(map(int,line.split()[2:])))
    d={i:(b,len(p),'residual')for i,(b,p,gap) in db.items() if gap}
    d.update({k:(b,x,'public') for k,b,x in public})
    d[60002]=(prev[60002][0],108,'focus')
    rng=random.Random(52013633)
    def draw(w):
        if not w:
            while True:
                b=list(range(25));rng.shuffle(b)
                if not sum(x>y for j,x in enumerate(b) if x<24 for y in b[j+1:])%2:return tuple(b)
        b=list(range(25));prev=-1;z=24
        for _ in range(w):
            q=rng.choice([p for p in (z-1,z+1,z-5,z+5) if 0<=p<25 and p!=prev and abs(p%5-z%5)+abs(p//5-z//5)==1])
            b[q],b[z]=b[z],b[q];prev,z=z,q
        return tuple(b)
    for name,k,n,w in [('uniform',71000,32,0),('walk80',72000,16,80),('walk300',73000,16,300),('md90',74000,32,0)]:
        for i in range(k,k+n):
            while True:
                b=draw(w)
                if b not in used and (name!='md90' or md(b)>=90):break
            used.add(b);d[i]=(b,w or None,name)
    return d
def split(d):
    rng=random.Random(431769)
    groups=[[],[]]
    for cat in ['residual','public','uniform','walk80','walk300','md90']:
        ids=[i for i in d if d[i][2]==cat];rng.shuffle(ids)
        for i in range(2):groups[i]+=ids[i::2]
    for g in groups:rng.shuffle(g)
    return groups
if __name__=='__main__':
    d=inputs()
    for name,ids in zip(['A','B','F'],split(d)+[[60002]]):
        with open('relay'+name+'.in','w')as out:
            for k in ids:print(k,-1,*d[k][0],file=out)
    with open('focus.in','w')as out:print(60002,110,*d[60002][0],file=out)
    with open('hard.in','w')as out:
        for k,(b,p,gap)in sorted(db.items()):
            if gap:print(k,len(p)+2,*b,p,file=out)
