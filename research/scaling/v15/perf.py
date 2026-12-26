from evaluate import *
b,_=source(7,'dev')
def run(c):
 keys=list(b)[c::8]
 data=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n' for i in keys)
 out=[]
 names=sys.argv[1:] or ['base','core','cache']
 for t in range(2):
    order=names[c%len(names):]+names[:c%len(names)]
    for name in (order if not t else order[::-1]):
        p=subprocess.run(['taskset','-c',str(c),'/tmp/fixed'+name,'7','1.3','5'],input=data,capture_output=True,text=True,check=True)
        for r in csv.DictReader(p.stdout.splitlines()):
            check(b[int(r['case'])],r['path'],7)
            assert int(r['expanded'])==1300000
            out.append(dict(model=name,trial=t,**r))
 return out
with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(run,range(8)),[])
for i in b:
 x=[r for r in rows if int(r['case'])==i]
 assert len(x)==2*len(set(r['model']for r in rows)) and len({r['path']for r in x})==1
with open('perf.csv','w')as f:
 writer=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');writer.writeheader();writer.writerows(rows)
for name in sorted(set(r['model']for r in rows)):
 print(name,*[sum(float(r['seconds'])for r in rows if r['model']==name and r['trial']==t)for t in range(2)])
