from bench10 import *
tag='dev2'
b,d=source(7,tag)
original={int(r['case']):r['path']for r in csv.DictReader(open('scout.csv'))if int(r['model'])==0}
if len(sys.argv)>1:
    def worker(c):
        ids=list(b)[c::8]
        seq=''.join(' '.join(map(str,[i,1,*b[i],original[i]]))+'\n'for i in ids)
        rows=[]
        arms=[0,1,2,3,4,5,6,7,8,14,17]
        for arm in arms[c:]+arms[:c]:
            p=subprocess.run(['taskset','-c',str(c),'/tmp/refine','7','.53',str(arm)],input=seq,text=True,capture_output=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()))
            assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i
                rows.append(dict(model=arm,public=d[i],**r))
        return rows
    with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
    with open('tails.csv','w')as f:
        out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
rows=list(csv.DictReader(open('tails.csv')))
for r in rows:
    i=int(r['case'])
    assert len(r['path'])==int(r['length'])<=len(original[i])
    check(b[i],r['path'],7)
print('initial',st.mean(map(len,original.values())))
compare(rows,False)
