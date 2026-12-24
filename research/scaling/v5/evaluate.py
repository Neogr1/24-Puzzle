from data import *
from paired import read
def fresh(w,n,offset):
    b,d=read(w)
    old={tuple(b[i]) for i in range(500) if i%12<offset}
    old.update(tuple(x) for _,_,x in synthetic(w,384,392821))
    ids=list(range(offset,500,12))
    assert not old.intersection(tuple(b[i])for i in ids)
    return [(i,d[i],b[i]) for i in ids]
def dev(w,n,seed):
    return [(int(r['case']),-1,list(map(int,r['board'].split())))for r in csv.DictReader(open(f'../v2/external/input{w}.csv'))][:n]
if __name__=='__main__':
    label=sys.argv[1];run.generate=fresh
    run.run('test',42,4,lambda w:[('/tmp/'+label,[1],4.70,label)])
