import sys,pickletools,re
from pathlib import Path
from run import read,run
def public(w,root):
    p='puzzle'+str(w*w-1)
    raw=(root/'data'/p/'test/data_0.pkl').read_bytes()
    states=[[(x-1)%(w*w) for x in v]for op,v,i in pickletools.genops(raw)if isinstance(v,bytes)and len(v)==w*w]
    refs={int(i):int(d)for i,d in re.findall(r'State: (\d+), .*?# Moves: (\d+),',(root/'results'/p/'output.txt').read_text())}
    assert len(states)==len(refs)==500 and len({tuple(b)for b in states})==500
    training={tuple(map(int,line.split()[:-1]))for line in open('../v5/second%d.txt'%w)}
    assert all(sorted(b)==list(range(w*w)) and tuple(b)not in training for b in states)
    for folder in ['next','extra']:
        b,d=read(w,folder)
        assert all(b[i]==states[i] and refs[i]==d[i]for i in b)
    return states,refs
if __name__=='__main__':
    w=int(sys.argv[2]);states,d=public(w,Path(sys.argv[1]))
    group=int(sys.argv[3]);b={i:v for i,v in enumerate(states)if i%12==group}
    if len(sys.argv)>4:run(w,b,d,list(map(int,sys.argv[4:])),4.70,'split'+str(group))
