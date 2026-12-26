from bench10 import *
b,d=source(7,'dev2')
def run():
    def worker(c):
        ids=list(b)[c::8]
        seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in ids)
        res=[]
        for t in range(4):
            mode=['plain','tag','tag','plain'][t^(c%2)]
            p=subprocess.run(['taskset','-c',str(c),'/tmp/'+mode,'7','30','0'],input=seq,text=True,capture_output=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()))
            assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i
                res.append(dict(kernel=mode,repeat=t//2,**r))
        return res
    with ThreadPoolExecutor(8) as pool:rows=sum(pool.map(worker,range(8)),[])
    with open('speed.csv','w')as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
if len(sys.argv)>1:run()
rows=list(csv.DictReader(open('speed.csv')))
for i,a in b.items():
    r=[x for x in rows if int(x['case'])==i]
    assert len(r)==4 and len(set((x['path'],x['expanded'])for x in r))==1
    assert all(int(x['passes'])==64 and len(x['path'])==int(x['length'])for x in r)
    for x in r:check(a,x['path'],7)
times=[]
for k in ['plain','tag']:
    sel=[x for x in rows if x['kernel']==k]
    secs=sum(float(x['seconds'])for x in sel)
    times.append(secs);print(k,len(sel),round(secs,4),round(sum(int(x['expanded'])for x in sel)/secs),'max KiB',max(int(x['rss_kib'])for x in sel))
print('speedup',times[0]/times[1])
