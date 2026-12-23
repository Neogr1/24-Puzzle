"""Frozen inputs, paired single-core tests, and independent path audit."""
import csv,random,subprocess,sys,os,statistics,concurrent.futures
from pathlib import Path
from collections import deque
ROOT=Path(__file__).resolve().parent
def neighbors(z,w):
    return [q for q in (z-w,z+w,z-1,z+1) if 0<=q<w*w and abs(q//w-z//w)+abs(q%w-z%w)==1]
def valid(b,w):
    z=b.index(w*w-1)
    inversions=sum(x>y for i,x in enumerate(b) if x!=w*w-1 for y in b[i+1:] if y!=w*w-1)
    return (inversions+(w-1-z//w if w%2==0 else 0))%2==0
def generate(w,count,seed=2026122401):
    rng=random.Random(seed+w)
    goal=tuple(range(w*w))
    seen={goal}
    rows=[]
    for i in range(count):
        while True:
            b=list(goal);rng.shuffle(b)
            if valid(b,w) and tuple(b) not in seen:break
        seen.add(tuple(b));rows.append((i,-1,b))
    return rows
def shallow(w):
    root=tuple(range(w*w));q=deque([(root,0)]);seen={root};picked={}
    while q:
        b,d=q.popleft();z=b.index(w*w-1)
        if d:picked.setdefault((d,z),(len(picked),d,list(b)))
        if d==10:continue
        for m in neighbors(z,w):
            c=list(b);c[z],c[m]=c[m],c[z];c=tuple(c)
            if c not in seen:seen.add(c);q.append((c,d+1))
    return list(picked.values())
def replay(b,path,w):
    b=b[:];z=b.index(w*w-1)
    for c in path:
        q=z+dict(U=-w,D=w,L=-1,R=1)[c]
        assert q in neighbors(z,w)
        b[z],b[q]=b[q],b[z];z=q
    assert b==list(range(w*w))
def run(binary,folder,count=18,seconds=5):
    folder.mkdir(parents=True,exist_ok=True)
    cpus=sorted(os.sched_getaffinity(0));assert len(cpus)>=3
    jobs=[]
    for j,w in enumerate((4,6,7)):
        boards=generate(w,count)
        (folder/f'input{w}.csv').write_text("case,known,board\n"+"".join(f"{i},{d},{' '.join(map(str,b))}\n" for i,d,b in boards))
        for k in range(3):
            lines=[]
            for i,d,b in boards[k::3]:
                # Rotate order and keep paired runs adjacent, using same CPU.
                for arm in [(i+t)%4 for t in range(4)]:
                    lines.append(' '.join(map(str,[i,arm,*b])))
            jobs.append((w,k,lines,cpus[(j*3+k)%len(cpus)]))
    def work(item):
        w,k,lines,cpu=item
        with open(folder/f'w{w}_{k}.csv','w')as out,open(folder/f'w{w}_{k}.log','w')as err:
            subprocess.run(['taskset','-c',str(cpu),binary,str(w),str(seconds)],input='\n'.join(lines)+'\n',text=True,stdout=out,stderr=err,check=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=min(len(cpus),9))as ex:list(ex.map(work,jobs))
def check(folder,seconds=5):
    for w in (4,6,7):
        boards={int(r['case']):list(map(int,r['board'].split())) for r in csv.DictReader(open(folder/f'input{w}.csv'))}
        data={}
        for f in sorted(folder.glob(f'w{w}_*.csv')):
            for r in csv.DictReader(open(f)):
                i,m=int(r['case']),int(r['arm']);assert (i,m) not in data and i in boards
                d=int(r['length'])
                if d>=0:
                    replay(boards[i],r['path'],w);assert d==len(r['path']) and d>=int(r['lower'])
                data[i,m]=r
        assert set(data)=={(i,m) for i in boards for m in range(4)}
        best={i:min([int(data[i,m]['length']) for m in range(4) if int(data[i,m]['length'])>=0],default=-1) for i in boards}
        print(w,'boards',len(boards))
        for m in range(4):
            rs=[data[i,m]for i in boards];ls=[int(r['length'])for r in rs];sol=[v for v in ls if v>=0]
            print(m,'solved',len(sol),'mean',statistics.mean(sol) if sol else None,'best',sum(v>=0 and v==best[i] for i,v in zip(boards,ls)),'time',round(statistics.mean(float(r['seconds'])for r in rs),3),'late',sum(float(r['seconds'])>seconds+.02 for r in rs),'RSS MiB',round(max(int(r['rss_kib'])for r in rs)/1024,1),'expanded',int(statistics.mean(int(r['expanded'])for r in rs)))
        for m in (1,2,3):
            pairs=[(int(data[i,0]['length']),int(data[i,m]['length'])) for i in boards if all(int(data[i,j]['length'])>=0 for j in (0,m))]
            print(m,'on common solved: W/T/L',sum(b<a for a,b in pairs),sum(b==a for a,b in pairs),sum(b>a for a,b in pairs),'saved',sum(a-b for a,b in pairs))
def test(binary,arms=4):
    for w in (4,6,7):
        rows=shallow(w)
        data=list(csv.DictReader(subprocess.run([binary,str(w),'5'],input=''.join(' '.join(map(str,[i,m,*b]))+'\n' for i,d,b in rows for m in range(arms)),text=True,capture_output=True,check=True).stdout.splitlines()))
        assert len(data)==len(rows)*arms
        for r in data:
            i=int(r['case']);_,d,b=rows[i]
            assert int(r['lower'])<=d==int(r['length']),r
            replay(b,r['path'],w)
        print(w,'BFS known-distance',len(rows),'paths',len(data),flush=True)
if __name__=='__main__':
    mode=sys.argv[1]
    if mode=='run':run(sys.argv[2],Path(sys.argv[3]),int(sys.argv[4]) if len(sys.argv)>4 else 18)
    elif mode=='check':check(Path(sys.argv[2]))
    else:test(sys.argv[2],int(sys.argv[3]) if len(sys.argv)>3 else 4)
