import sys,re,pickletools
sys.path.insert(0,'../v7')
from stats6 import *
root=Path('/tmp/deep')
states=[[(x-1)%49 for x in v]for op,v,i in pickletools.genops((root/'data/puzzle48/test/data_0.pkl').read_bytes())if isinstance(v,bytes)and len(v)==49]
refs={int(i):int(d)for i,d in re.findall(r'State: (\d+), .*?# Moves: (\d+),',(root/'results/puzzle48/output.txt').read_text())}
assert len(states)==len(refs)==500
def source(tag):
    size,offset,seed={'dev':(12,4,353525),'test':(16,3,216451),'confirm':(24,8,473559),'final':(32,11,784917),'fresh':(32,5,920791)}[tag]
    rng=random.Random(seed)
    out={}
    for i in range(size):
        idx=i*12+offset
        out[idx]=states[idx]
        b=list(range(49))
        while True:
            rng.shuffle(b)
            if sum(t>u for j,t in enumerate(b)if t<48 for u in b[j+1:])%2==0:break
        out[1000+i]=b
    return out
def stats(rows):
    base={}
    for arm in sorted(set(int(r['model'])for r in rows)):
        rr=[r for r in rows if int(r['model'])==arm]
        a={int(r['case']):int(r['length'])for r in rr}
        if not arm:base=a
        assert a.keys()==base.keys()
        ds=[base[i]-a[i]for i in base]
        print(arm,len(a),round(st.mean(a.values()),3),'saved',round(st.mean(ds),3),*[round(st.mean(base[i]-a[i] for i in a if (i>=1000)==f),3)for f in [False,True]],'W/T/L',sum(x>0 for x in ds),ds.count(0),sum(x<0 for x in ds),'passes',round(st.mean(int(r['passes'])for r in rr)),'nodes',round(st.mean(int(r['expanded'])for r in rr)),flush=True)
def run(tag,t,name,arms,exe):
    b=source(tag)
    def worker(c):
        rows=[]
        ids=list(b)[c::8]
        for a in arms[(c//2)%len(arms):]+arms[:(c//2)%len(arms)]:
            data=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n' for i in ids)
            fixed='fixed' in exe
            p=subprocess.run(['taskset','-c',str(8 if name=='equivalent' else c),exe if a or fixed else '/tmp/base','7',str(t),str(a if a or fixed else 5)],input=data,capture_output=True,text=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()));assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i and len(r['path'])==int(r['length'])
                if fixed:assert int(r['expanded'])<=round(t*1000000)
                else:assert float(r['seconds'])<5
                check(b[i],r['path'],7)
                rows.append(dict(model=a,public=refs.get(i,-1),**r))
        return rows
    with ThreadPoolExecutor(8) as pool:rows=sum(pool.map(worker,range(8)),[])
    with open(name+'.csv','w')as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
    stats(rows)
if __name__=='__main__':
    exe,name,tag,t,*arms=sys.argv[1:]
    run(tag,float(t),name,list(map(int,arms)),exe)
