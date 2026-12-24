from pilot import run,sys,csv
from pathlib import Path
from bench import valid
import re,pickletools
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
def sample(w,n,seed):
    states,refs=read(w)
    return [(i,refs[i],states[i])for i in range(1,500,12)]
run.generate=sample
if __name__=='__main__':
    name=sys.argv[1]
    run.run('paired',42,0,lambda w:[('/tmp/'+name,[0 if name=='abl3' else 1],4.70,name)])
