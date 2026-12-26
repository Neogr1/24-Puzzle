from check import *
tag='p3_5'
b,d=source(7,tag)
initial=list(csv.DictReader(open(tag+'.csv')))
if len(sys.argv)>1:
    def worker(c):
        ids=list(b)[c::8]
        seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in ids)
        p=subprocess.run(['taskset','-c',str(c),'/tmp/v10','7','4.7','0'],input=seq,text=True,capture_output=True,check=True)
        rr=list(csv.DictReader(p.stdout.splitlines()))
        assert len(rr)==len(ids)
        rows=[]
        for i,r in zip(ids,rr):
            assert int(r['case'])==i
            rows.append(dict(model='1',public=d[i],**r))
        return rows
    with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
    with open('ablation.csv','w')as f:
        out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
r=verify(tag,'ablation')
rows=r+initial
compare(rows)
mid,full=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a} for a in [1,5]]
report(mid,full,'additional polish change')
