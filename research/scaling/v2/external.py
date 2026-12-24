from run import *
import re,pickletools,statistics as st
from bench import valid
def read(w):
    root=Path(sys.argv[2]);p='puzzle'+str(w*w-1)
    raw=(root/'data'/p/'test/data_0.pkl').read_bytes()
    states=[[(x-1)%(w*w) for x in v]for op,v,i in pickletools.genops(raw)if isinstance(v,bytes)and len(v)==w*w]
    refs={int(i):int(d)for i,d in re.findall(r'State: (\d+), .*?# Moves: (\d+),',(root/'results'/p/'output.txt').read_text())}
    assert len(states)==len(refs)==500
    for i,b in enumerate(states):
        assert sorted(b)==list(range(w*w)) and valid(b,w)
        assert (refs[i]-(b.index(w*w-1)//w+b.index(w*w-1)%w))%2==0
    return states,refs
import run as runner
def sample(w,n,seed):
    states,_=read(w)
    return [(i,-1,states[i])for i in range(0,500,12)]
if sys.argv[1]=='run':
    runner.generate=sample
    run('external',42,0,lambda w:[('/tmp/window',[1],4.70,'e')])
from stats import audit
for w in (6,7):
    states,refs=read(w)
    boards,g=audit('external',w)
    assert boards=={i:b for i,d,b in sample(w,42,0)}
    assert set(g['e1'])==set(boards)
    pairs=[(refs[i],int(r['length']))for i,r in g['e1'].items()if int(r['length'])>=0 and float(r['seconds'])<=5]
    print(w,len(pairs),'ref',st.mean(a for a,b in pairs),'ours',st.mean(b for a,b in pairs),'W/T/L',sum(a>b for a,b in pairs),sum(a==b for a,b in pairs),sum(a<b for a,b in pairs))
