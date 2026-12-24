import csv,sys,subprocess,os,statistics as st,random,math
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
def read(w,folder):
    loc=Path('../v5')/folder
    boards={int(i):list(map(int,b.split()))for i,b in list(csv.reader(open(loc/f'input{w}.csv')))[1:]}
    refs={int(i):int(d)for i,d,*_ in list(csv.reader(open(loc/f'compare{w}.csv')))[1:]}
    return boards,refs
def check(b,path,w):
    n=w*w
    a=b.copy();z=a.index(n-1)
    for m in path:
        q=z+dict(U=-w,D=w,L=-1,R=1)[m]
        assert 0<=q<n and abs(z//w-q//w)+abs(z%w-q%w)==1
        a[q],a[z]=a[z],a[q];z=q
    assert a==list(range(n))
def run(w,boards,refs,arms,t,folder):
    Path(folder).mkdir(exist_ok=True)
    def worker(c):
        rows=[]
        for a in (arms if c%2==0 else arms[::-1]):
            ids=list(boards)[c::8]
            if not ids:continue
            seq=''.join(' '.join(map(str,[i,1,*boards[i]]))+'\n'for i in ids)
            official=folder.startswith("split") or folder=="uniform"
            engine=("/tmp/v6ref" if a==0 else "/tmp/v7") if official else os.getenv("ENGINE","/tmp/search7")
            p=subprocess.run(['taskset','-c',str(c),engine,str(w),str(t),str((106 if a==0 else 13) if official else a)],cwd="../v6" if official and a==0 else ".",input=seq,text=True,capture_output=True,check=True)
            rec=list(csv.DictReader(p.stdout.splitlines()))
            assert len(rec)==len(ids)
            for i,r in zip(ids,rec):
                assert int(r['case'])==i
                if int(r['length'])>=0:
                    assert len(r['path'])==int(r['length'])
                    check(boards[i],r['path'],w)
                rows.append(dict(model=a,public=refs[i],**r))
        return rows
    with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
    with open(f'{folder}/out{w}.csv','w')as f:
        out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n");out.writeheader();out.writerows(rows)
    for a in arms:
        x=[r for r in rows if r['model']==a]
        ds=[int(r['length'])-int(r['public'])for r in x if int(r['length'])>=0]
        print(w,a,len(ds),round(st.mean(ds),3),sum(i<0 for i in ds),ds.count(0),max(ds),round(st.mean(int(r['passes'])for r in x),1),flush=True)
if __name__=='__main__':
    w=int(sys.argv[1]);b,d=read(w,'next')
    run(w,dict(list(b.items())[:int(sys.argv[2])]),d,list(map(int,sys.argv[5:])),float(sys.argv[3]),sys.argv[4])
