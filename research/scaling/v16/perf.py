from bench import *
b=source('dev')
names=sys.argv[1:] or ['base','moves','fast']
def worker(c):
    rows=[]
    ids=list(b)[c::8]
    for trial in range(2):
        order=names[c%len(names):]+names[:c%len(names)]
        for name in (order if not trial else order[::-1]):
            data=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n' for i in ids)
            p=subprocess.run(['taskset','-c',str(c),'/tmp/fixed'+name,'7','1.5','0'],input=data,capture_output=True,text=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()));assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i and int(r['expanded'])==1500000
                check(b[i],r['path'],7)
                rows.append(dict(model=name,trial=trial,**r))
    return rows
with ThreadPoolExecutor(8) as pool:rows=sum(pool.map(worker,range(8)),[])
for i in b:assert len({r['path']for r in rows if int(r['case'])==i})==1
with open('perf.csv','w')as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
for m in names:print(m,*[round(sum(float(r['seconds'])for r in rows if r['model']==m and r['trial']==j),4) for j in (0,1)])
