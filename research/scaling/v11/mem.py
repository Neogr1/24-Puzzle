import sys
sys.path.insert(0,'../v10')
from bench10 import *
def trial(name,models,passes=64,tag='dev2'):
    b,_=source(7,tag)
    def worker(c):
        ids=list(b)[c::8]
        seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in ids)
        res=[]
        for mode in models[c%len(models):]+models[:c%len(models)]:
            p=subprocess.run(['taskset','-c',str(c),'/tmp/'+mode,'7','45','5'],input=seq,text=True,capture_output=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()))
            assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i and int(r['passes'])==passes
                check(b[i],r['path'],7)
                res.append(dict(kernel=mode,**r))
        return res
    with ThreadPoolExecutor(8) as pool:rows=sum(pool.map(worker,range(8)),[])
    with open(name+'.csv','w')as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
def audit(name,models,passes=64,tag='dev2'):
    b,_=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*len(models)
    for i,a in b.items():
        r=[x for x in rows if int(x['case'])==i]
        assert len(r)==len(models) and {x['kernel']for x in r}==set(models)
        assert len(set((x['path'],x['expanded'])for x in r))==1
        assert all(int(x['passes'])==passes and len(x['path'])==int(x['length'])for x in r)
        for x in r:check(a,x['path'],7)
    times=[]
    for k in models:
        sel=[x for x in rows if x['kernel']==k]
        secs=sum(float(x['seconds'])for x in sel)
        times.append(secs);print(k,len(sel),round(secs,4),round(sum(int(x['expanded'])for x in sel)/secs),'max KiB',max(int(x['rss_kib'])for x in sel),'speed',times[0]/times[-1])
if __name__=='__main__':
    name,*models=sys.argv[1:]
    trial(name,models);audit(name,models)
