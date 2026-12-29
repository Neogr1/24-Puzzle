from pathlib import Path
import sys,csv,random
R=Path(__file__).resolve().parent
sys.path.insert(0,str(R.parent/'relay'))
from inputs import inputs,md,db,rows,newboards
from data import play
def data():
    d=inputs()
    witness={}
    for p in ['recover24/addL','recover24/addR','relay/challenge']:
        for row in csv.DictReader((R.parent/(p+'.csv')).open()):
            k=int(row['id']);s=row['path']
            if k in (351,71019) and s:
                assert play(s,d[k][0])==tuple(range(25));witness[k]=s
    assert len(witness[351])==108 and len(witness[71019])==105
    d[71019]=(d[71019][0],105,'focus')
    return d,witness
def test_set(d):
    seen={v[0] for v in d.values()}|{b for _,b,_ in rows}|{b for b,p in newboards().values()}|{v[0] for v in db.values()}
    for line in open('benchmarks/deepcubea496.txt'):
        if line.strip() and not line.startswith('#'):seen.add(tuple(map(int,line.split()[2:])))
    rng=random.Random(673415241)
    def draw(n):
        if not n:
            while True:
                b=list(range(25));rng.shuffle(b)
                if sum(x>y for j,x in enumerate(b)if x<24 for y in b[j+1:])%2==0:return tuple(b)
        b=list(range(25));z=24;last=-1
        for j in range(n):
            p=rng.choice([x for x in [z-1,z+1,z-5,z+5] if 0<=x<25 and x!=last and abs(x%5-z%5)+abs(x//5-z//5)==1])
            b[p],b[z]=b[z],b[p];last,z=z,p
        return tuple(b)
    new={}
    for name,i,count,w in [('uniform',81000,32,0),('walk80',82000,16,80),('walk300',83000,16,300),('md90',84000,32,0)]:
        for k in range(i,i+count):
            while True:
                b=draw(w)
                if b not in seen and (name!='md90' or md(b)>=90):break
            seen.add(b);new[k]=(b,w or None,name)
    return new
def groups(d):
    rng=random.Random(772441)
    result={'A':[],'B':[]}
    for name in ['public','residual','uniform','walk80','walk300','md90']:
        ids=[i for i,v in d.items() if v[2]==name and (i<50000 or i>=81000)]
        rng.shuffle(ids)
        for j,t in enumerate('AB'):result[t]+=ids[j::2]
    for g in result.values():rng.shuffle(g)
    result['X']=[351,71019]
    return result
if __name__=='__main__':
    d,refs=data()
    with open('spot.in','w')as f:
        for k,s in refs.items():print(k,len(s)+2,*d[k][0],s,file=f)
    with open('set36.in','w')as f:
        for k,(b,n,tag)in sorted(d.items()):
            if tag=='residual':print(k,n+2,*b,file=f)
    d.update(test_set(d))
    for g,ids in groups(d).items():
        with open('batch'+g+'.in','w')as f:
            for k in ids:print(k,-1,*d[k][0],file=f)
