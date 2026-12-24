from data import *
run.generate=synthetic
if sys.argv[1]=='run':run.run('second',384,392821,lambda w:[('/tmp/solver',[1],.65,'s')])
for w in (6,7):
    boards,g=audit('second',w)
    assert len(boards)==len(g['s1'])==384
    original=[r.split() for r in Path(f'train{w}.txt').read_text().splitlines()]
    with open(f'second{w}.txt','w')as out:
        count=total=0
        for i,b in boards.items():
            p=g['s1'][i]['path'];r=original[i]
            assert list(map(int,r[:-1]))==b
            if not p or len(p)>len(r[-1]):p=r[-1]
            total+=len(r[-1])-len(p);count+=len(p)<len(r[-1])
            print(*b,p,file=out)
        print(w,count,total)
