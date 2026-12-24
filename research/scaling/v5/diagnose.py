"""Post-hoc diagnostic only. Does not update solver or train on reference moves."""
from evaluate import *
from bench import replay
import pickletools,itertools,statistics as st
def reference(w):
    arr=[];moves=[];found=False
    path=Path(sys.argv[2])/'results'/f'puzzle{w*w-1}'/'results.pkl'
    for op,v,i in pickletools.genops(path.read_bytes()):
        if not found:
            if isinstance(v,bytes)and len(v)==w*w:arr.append([(t-1)%(w*w) for t in v])
            if v=='solutions':found=True
        elif op.name=='BININT1':moves.append(v)
        elif op.name=='APPENDS'and moves:
            yield arr[len(done)],moves
            done.append(1);moves=[]
            if len(done)==500:return
def backward(b,path,w):
    pos=[b.index(t)for t in range(w*w)]
    return profile(pos,''.join(dict(U='D',D='U',L='R',R='L')[c]for c in reversed(path)),w,w*w-1)
def profile(b,path,w,z=None):
    b=b[:];z=b.index(w*w-1) if z is None else z
    def md():return sum(abs(i//w-t//w)+abs(i%w-t%w) for i,t in enumerate(b)if i!=z)
    start=md();prev=start;hits=[0]*4
    for m in path:
        q=z+dict(U=-w,D=w,L=-1,R=1)[m]
        b[z],b[q]=b[q],b[z];z=q
        v=md()
        if v>prev:hits[min(3,4*prev//start)]+=2
        prev=v
    assert sum(hits)==len(path)-start and prev==0
    return hits
for w in (6,7):
    done=[];pairs=list(reference(w))
    assert len(pairs)==500
    b,d=read(w)
    def decode(m,order):return ''.join(order[x]for x in m)
    orders=[]
    for order in itertools.permutations('UDLR'):
        try:replay(b[0],decode(pairs[0][1],order),w)
        except AssertionError:continue
        orders.append(order)
    assert len(orders)==1
    order=orders[0]
    for i,(board,moves)in enumerate(pairs):
        assert b[i]==board and len(moves)==d[i]
        replay(board,decode(moves,order),w)
    print(w,'500 public solutions replayed')
    diff=[];rev=[]
    for folder in ('test','confirm'):
        for f in sorted(Path(folder).glob(f'solver{w}_*.csv')):
            for r in csv.DictReader(f.open()):
                i=int(r['case']);path=r['path'];replay(b[i],path,w)
                public=profile(b[i],decode(pairs[i][1],order),w);ours=profile(b[i],path,w)
                rev.append([x-y for x,y in zip(backward(b[i],path,w),backward(b[i],decode(pairs[i][1],order),w))])
                diff.append([x-y for x,y in zip(ours,public)])
    assert len(diff)==84
    print(w,'extra moves attributable to distance-increasing moves, by remaining MD fraction, from low to high',list(map(sum,zip(*diff))), 'net',sum(map(sum,diff)))
    print(w,"backward bins",list(map(sum,zip(*rev))),"net",sum(map(sum,rev)))
