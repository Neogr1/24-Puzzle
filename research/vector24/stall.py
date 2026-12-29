"""Post-hoc stress test. All states have already been used. Keep both repeats."""
from post import design
from report import read,timed,budget,dev
import random,sys
def sample_stalled():
    d,_,_,_=design()
    eligible=set()
    for tag in ['ztrialA','ztrialB','ubaseE','ubaseF','known']:
        for r in read(tag):
            if int(r['seed'])==int(r['four'])>=110:eligible.add(int(r['id']))
    pad=sorted((i for i in dev() if i not in eligible),key=lambda i:(-d[i][1],i))
    ids=sorted(eligible)+pad[:(-len(eligible))%16]
    random.Random(7815206).shuffle(ids)
    order=dict(A=ids[::2],B=ids[1::2])
    for t,pair in zip('CD',list(order.values())):order[t]=pair[5:]+pair[:5]
    return d,order,eligible
if __name__=='__main__':
    if not __debug__:raise RuntimeError('enable assertions')
    d,g,eligible=sample_stalled()
    if 'prep' in sys.argv:
        for t,ids in g.items():
            with open('stall'+t+'.in','w')as f:
                for i in ids:print(i,-1,*d[i][0],file=f)
    else:
        for pair,variant in [('AB','stalled'),('CD','stalled'),('AB','priority')]:
            a,b=[{i:r for t in pair for i,r in timed(v+t,d,g[t]).items()}for v in ['plain',variant]]
            print(variant,pair,budget(a),budget(b))
            for name,ids in [('eligible',sorted(eligible)),('padding',sorted(set(a)-eligible))]:
                delta=[len(a[i]['path'])-len(b[i]['path']) for i in ids]
                print(name,len(ids),'W/T/L',sum(q>0 for q in delta),delta.count(0),sum(q<0 for q in delta),'moves saved',sum(delta))
            for i in sorted(a):
                x,y=[len(r[i]['path'])for r in (a,b)]
                if x!=y or i==20174:
                    print('stall',i,x,y,b[i]['updates'])
