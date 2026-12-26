from test9 import *
b=[list(map(int,s.split()[:-1])) for s in open('../v5/second7.txt')]
orig=[len(s.split()[-1]) for s in open('../v5/second7.txt')]
def teach(c):
    ids=list(range(c,len(b),8))
    seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n' for i in ids)
    p=subprocess.run(['taskset','-c',str(c),'/tmp/v8','7','.87','11'],input=seq,text=True,capture_output=True,cwd='../v8',check=True)
    rows=list(csv.DictReader(p.stdout.splitlines()))
    assert len(rows)==len(ids)
    for r,i in zip(rows,ids):
        assert int(r['case'])==i
        check(b[i],r['path'],7)
    return {i:r['path']for i,r in zip(ids,rows)}
if __name__=='__main__':
    with ThreadPoolExecutor(8) as pool:sol={i:p for d in pool.map(teach,range(8))for i,p in d.items()}
    with open('strong.txt','w')as out:
        for i,s in enumerate(b):print(*s,sol[i],file=out)
    print(st.mean(orig),st.mean(map(len,sol.values())))
