"""Shortest achievable replacement using a contiguous piece of a supplied witness."""
import csv,sys
from bridge_audit import states,check
def run(inp,refs):
    inputs={int(i):(int(d),x,y,tuple(map(int,b))) for i,d,x,y,sec,*b in map(str.split,open(inp)) if len(x)>int(d)}
    best={}
    for r in csv.DictReader(open(refs)):
        i=int(r['case']);d,x,y,b=inputs[i];opt=r['path']
        check(len(opt)==d,i);mid=states(b,opt)
        loc={s:j for j,s in enumerate(mid)}
        choices=[('A',x)]+([('B',y)] if x!=y and len(y)>=len(x) else [])
        for tag,l in choices:
            for tag2,r in choices:
                left=[(p,loc[s]) for p,s in enumerate(states(b,l)) if s in loc]
                right=[(len(r)-q,loc[s]) for q,s in enumerate(states(b,r)) if s in loc]
                for p,a in left:
                    for tail,c in right:
                        if a>c or p+tail+c-a>len(x)-2:continue
                        path=l[:p]+opt[a:c]+r[len(r)-tail:]
                        check(len(path)>=d,i);states(b,path)
                        best[i,tag+tag2]=min(best.get((i,tag+tag2),999),len(x)-p-tail)
    print('case,AA,AB,BA,BB')
    for i in sorted(set(i for i,t in best)):print(i,*[best.get((i,t),'') for t in ['AA','AB','BA','BB']],sep=',')
if __name__=='__main__':run(*sys.argv[1:])
