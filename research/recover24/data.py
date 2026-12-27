from pathlib import Path
import csv,random
root=Path('benchmarks')
def play(path,board=None):
    b=list(range(25)) if board is None else list(board)
    z=b.index(24)
    for c in (path[::-1] if board is None else path):
        p=z+dict(L=-1,R=1,U=-5,D=5)[c]*(-1 if board is None else 1)
        assert 0<=p<25 and abs(z%5-p%5)+abs(z//5-p//5)==1
        b[z],b[p]=b[p],b[z];z=p
    return tuple(b)
def archive():
    db={}
    for m in (12,23,25,32):
        for f,add in [(root/f'relative_robust/screen_{m}.csv',0), (root/f'relative_transfer/pilot_{m}.csv',40000) if m!=32 else (root/'relative_robust/early_4.csv',0)]:
            for r in csv.DictReader(open(f)):
                k=int(r['case'])+add
                assert int(r['length'])==len(r['path'])
                db.setdefault(k,{})[int(r['mode'])]=r['path']
    rows={}
    for k,d in db.items():
        assert len(d)==4
        paths=sorted(d.values(),key=lambda x:(len(x),x))
        b=play(paths[0])
        assert all(play(p,b)==tuple(range(25)) for p in paths)
        rows[k]=b,paths[0],len(d[33 if k>40000 else 32])-len(paths[0])
    assert len(rows)==800 and len(set(x[0]for x in rows.values()))==800
    return rows
def write(name,rows):
    with open(name+'.in','w')as f:
        for k,(b,path,d) in sorted(rows.items()):print(k,len(path)+2,*b,path,file=f)
if __name__=='__main__':
    db=archive()
    for name,subset in [('dev',{i:v for i,v in db.items()if v[2] and i<40000}),('check',{i:v for i,v in db.items()if v[2] and i>40000}),('train',{i:v for i,v in db.items() if i<40000 and not v[2]})]:
        print(name,len(subset));write(name,subset)
    assert all(v[2] in [0,2] for v in db.values())
