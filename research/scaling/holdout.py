"""New seed after choosing candidate arms on pilot. Nominal 4.70s + cleanup."""
import csv,sys,os,subprocess,concurrent.futures
from pathlib import Path
import bench
def run(binary,folder):
    folder.mkdir(parents=True,exist_ok=True)
    cpus=sorted(os.sched_getaffinity(0));jobs=[]
    for j,w in enumerate((6,7)):
        boards=bench.generate(w,12,seed=2026122402)
        (folder/f'input{w}.csv').write_text('case,known,board\n'+''.join(f"{i},{d},{' '.join(map(str,b))}\n"for i,d,b in boards))
        arms=(0,2,5)if w==6 else (0,3,4)
        for k in range(3):
            seq=''.join(' '.join(map(str,[i,arms[(i+t)%3],*b]))+'\n'for i,d,b in boards[k::3]for t in range(3))
            jobs.append((w,k,seq,cpus[j*3+k]))
    def work(job):
        w,k,seq,cpu=job
        with open(folder/f'w{w}_{k}.csv','w')as out,open(folder/f'w{w}_{k}.log','w')as err:
            subprocess.run(['taskset','-c',str(cpu),binary,str(w),'4.70'],input=seq,text=True,stdout=out,stderr=err,check=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=6)as ex:list(ex.map(work,jobs))
def check(folder):
    import statistics
    for w in (6,7):
        boards={int(r['case']):list(map(int,r['board'].split()))for r in csv.DictReader(open(folder/f'input{w}.csv'))}
        data={(int(r['case']),int(r['arm'])):r for f in folder.glob(f'w{w}_*.csv')for r in csv.DictReader(open(f))}
        arms=(0,2,5)if w==6 else(0,3,4)
        assert set(data)=={(i,m)for i in boards for m in arms}
        print(w,'holdout',len(boards))
        for m in arms:
            rs=[data[i,m]for i in boards];lengths=[int(r['length'])for r in rs]
            for i,r in zip(boards,rs):
                if int(r['length'])>=0:
                    bench.replay(boards[i],r['path'],w)
                    assert len(r['path'])==int(r['length'])>=int(r['lower'])
            p=[(int(data[i,0]['length']),int(data[i,m]['length']))for i in boards if int(data[i,0]['length'])>=0 and int(data[i,m]['length'])>=0]
            print(m,'solved',sum(v>=0 for v in lengths),'mean solved',round(statistics.mean(v for v in lengths if v>=0),2),'W/T/L vs0 common',sum(b<a for a,b in p),sum(a==b for a,b in p),sum(b>a for a,b in p),'max time',max(float(r['seconds'])for r in rs),'late >5',sum(float(r['seconds'])>5 for r in rs),'RSS process peak',round(max(int(r['rss_kib'])for r in rs)/1024,2))
if __name__=='__main__':
    if sys.argv[1]=='run':run(sys.argv[2],Path(sys.argv[3]))
    else:check(Path(sys.argv[2]))
