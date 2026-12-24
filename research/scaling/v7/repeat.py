from bench import *
root=Path(sys.argv[1])
w=7
states,d=cases(w,'split11',root)
wins=[r for r in csv.DictReader(open('split11/out7.csv'))if r['model']=='1'and int(r['length'])<int(r['public'])]
def worker(c):
    out=[]
    for r in wins[c::8]:
        i=int(r['case'])
        seq=' '.join(map(str,[i,1,*states[i]]))+'\n'
        p=subprocess.run(['taskset','-c',str(c),'/tmp/v7','7','4.70','13'],text=True,input=seq*2,capture_output=True,check=True)
        records=list(csv.DictReader(p.stdout.splitlines()))
        assert len(records)==2
        for j,x in enumerate(records,1):
            assert int(x['case'])==i and int(x['length'])==len(x['path']) and float(x['seconds'])<=5
            check(states[i],x['path'],7)
            out.append(dict(public=d[i],first=r['length'],repeat=j,**x))
    return out
with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
with open('repeat.csv','w')as f:
    out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n')
    out.writeheader();out.writerows(rows)
print([(r['case'],r['public'],r['first'],r['length'])for r in rows])
