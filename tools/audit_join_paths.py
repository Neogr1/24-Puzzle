"""Did shorter join solutions pass the original corner? Reconstruct states, not just prefixes."""
from score_tail import audit,groups,corner,check,wtl,history
from score_tail2 import panel,policies
import sys
from pathlib import Path
from collections import Counter
def trajectory(b,p):
    b=list(b);z=b.index(24)
    yield tuple(b)
    for x in p:
        q=z+dict(L=-1,R=1,U=-5,D=5)[x]
        b[q],b[z]=b[z],b[q];z=q
        yield tuple(b)
def run(src):
    rows,bs=audit(src,panel(),policies)
    for g,name in enumerate(groups):
        ids=[i for group,i in bs if group==g]
        counts=Counter();details=[]
        for i in ids:
            a=rows[g,i,'join'];be=rows[g,i,'backbeam'];b=bs[g,i][2]
            gain=len(a['seed'])-len(a['path'])
            if not gain:continue
            counts['gains']+=1
            counts['first changed']+=a['seed'][0]!=a['path'][0]
            kind=int(be['which'])
            if kind<0:counts['none']+=1;continue
            p=be[history[kind]]
            cp,cut=corner(b,p);check(cp is not None,i)
            key='seed' if kind==3 else 'earlier'
            counts[key]+=1
            trail=list(trajectory(b,a['path']))
            counts[key+' prefix changed']+=a['path'][:cut]!=p[:cut]
            counts[key+' bypassed']+=cp not in trail
            if cp not in trail:
                details.append((i,cut,p[:cut],a['path'][:cut],len(a['seed']),be['n'],a['n']))
        print(name,counts,details)
        for x in ('live','forward','reverse','backbeam'):
            print('join vs',x,wtl([rows[g,i,x]['n']-rows[g,i,'join']['n'] for i in ids]))
if __name__=='__main__':run(Path(sys.argv[1]))
