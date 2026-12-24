from public import public
from run import *
from stats6 import report
def uniform(w,seed,count):
    rng=random.Random(seed+w)
    boards={}
    for i in range(count):
        b=list(range(w*w))
        while True:
            rng.shuffle(b)
            inv=sum(t>u for j,t in enumerate(b)if t<w*w-1 for u in b[j+1:])
            if (inv+(w-1-b.index(w*w-1)//w)*(w%2==0))%2==0:break
        boards[1000+i]=b
    return boards
def cases(w,kind,root):
    states,d=public(w,root)
    if kind=='uniform':
        b=uniform(w,781089,32)
        used={tuple(v)for v in states}
        used.update(tuple(map(int,line.split()[:-1]))for line in open('../v5/second%d.txt'%w))
        assert not used.intersection(tuple(v)for v in b.values())
        return b,dict.fromkeys(b,-1)
    group=int(kind[-2:])
    b={i:s for i,s in enumerate(states)if i%12==group}
    return b,{i:d[i]for i in b}
def audit(w,folder,root):
    b,d=cases(w,folder,root)
    rows=list(csv.DictReader(open(f'{folder}/out{w}.csv')))
    assert len(rows)==len(b)*2
    print(folder,w,len(b))
    for a in [0,1]:
        vals={}
        x=[r for r in rows if int(r['model'])==a]
        for r in x:
            i=int(r['case']);L=int(r['length'])
            assert i in b and i not in vals and d[i]==int(r['public'])
            assert int(r['lower'])<=L==len(r['path']) and 0<float(r['seconds'])<=5
            check(b[i],r['path'],w)
            vals[i]=L
        assert vals.keys()==b.keys()
        print('v'+str(6+a),'max seconds/MiB %.5f %.2f'%(max(float(r['seconds'])for r in x),max(int(r['rss_kib'])for r in x)/1024))
        if folder!='uniform':
            report(d,vals,'vs public')
            print('wins',[(i,d[i],v)for i,v in vals.items()if v<d[i]])
        if not a:base=vals
        else:report(base,vals,'v7 vs v6')
if __name__=='__main__':
    root=Path(sys.argv[1]);w=int(sys.argv[2]);folder=sys.argv[3]
    if len(sys.argv)>4:
        b,d=cases(w,folder,root)
        run(w,b,d,[0,1],4.70,folder)
    audit(w,folder,root)
