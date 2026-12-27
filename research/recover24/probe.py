from fresh import newboards, read, bind, check
from describe import describe, sys
from paired import test

def reference():
    boards=newboards()
    results=check(read('baseX')+read('baseY'),boards)
    return {k:(b,results[k]['path'],0)for k,(b,_) in boards.items()}

def evaluate():
    refs=reference()
    items=read('probe')
    assert len(items)==576
    assert {(int(r['id']),int(r['arm']),int(r['schedule']))for r in items}=={(k,a,s) for k in refs for a in range(2) for s in range(3)}
    describe(items,refs)
    test('probe')
    for a in '01':
        print('shorter than baseline, arm',a,sorted({int(r['id']) for r in items if r['arm']==a and r['path'] and len(r['path'])<len(refs[int(r['id'])][1])}))

if __name__=='__main__':
    if 'combine' in sys.argv:
        bind('probe',576)
        evaluate()
    else:
        with open('probe.in','w')as out:
            for k,(b,path,_) in reference().items():
                print(k,len(path)+2,*b,path,file=out)
