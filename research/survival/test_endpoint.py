"""Exercise both endpoint updates against exact short distances."""
import csv
import io
import subprocess
import sys
from collections import deque
from probe import replay

def test(binary):
    root = tuple(range(25))
    seen = {root}
    queue = deque([(root,0)])
    samples = {}
    while queue:
        b,d = queue.popleft()
        if d:
            samples.setdefault((d,b.index(24)),b)
        if d==12: continue
        z = b.index(24)
        for q in (z+1,z-1,z+5,z-5):
            if not 0<=q<25 or abs(z//5-q//5)+abs(z%5-q%5)!=1: continue
            child=list(b)
            child[z],child[q]=child[q],child[z]
            t=tuple(child)
            if t not in seen:
                seen.add(t)
                queue.append((t,d+1))
    cases=list(samples.items())
    lines=[' '.join(map(str,(i,d+2,*b))) for i,((d,_),b) in enumerate(cases)]
    for args,modes in [([],5),(['access'],5),(['confirm'],4),(['light'],1)]:
        check(binary,args,modes,cases,lines)

def check(binary,args,modes,cases,lines):
    result=subprocess.run([binary,'1024',*args],input='\n'.join(lines)+'\n',text=True,capture_output=True,check=True)
    done=set()
    for r in csv.DictReader(io.StringIO(result.stdout)):
        i,j=int(r['case']),int(r['mode'])
        assert (i,j) not in done
        done.add((i,j))
        (d,_),b=cases[i]
        assert len(r['path'])==d,(i,j,d)
        replay(list(b),r['path'])
    assert done=={(i,j) for i in range(len(cases)) for j in range(modes)}
    print('mode',args or ['original'],'boards',len(cases),'verified',len(done))

if __name__=='__main__':
    if not __debug__: raise RuntimeError('assertions required')
    test(sys.argv[1])
