import sys,subprocess,os,csv,concurrent.futures
from pathlib import Path
sys.path.insert(0,'..')
from bench import generate,replay
def run(folder,n,seed,settings,widths=(6,7)):
    folder=Path(folder);folder.mkdir(exist_ok=True)
    cpus=sorted(os.sched_getaffinity(0));jobs=[]
    for j,w in enumerate(widths):
        boards=generate(w,n,seed)
        (folder/f'input{w}.csv').write_text('case,board\n'+''.join(f"{i},{' '.join(map(str,b))}\n" for i,_,b in boards))
        for k in range(4):
            jobs.append((w,boards[k::4],k,cpus[(4*j+k)%len(cpus)]))
    def work(job):
        w,rows,k,cpu=job
        for binary,arms,secs,name in settings(w):
            seq=''.join(' '.join(map(str,[i,arms[(i+t)%len(arms)],*b]))+'\n' for i,_,b in rows for t in range(len(arms)))
            with open(folder/f'{name}{w}_{k}.csv','w') as out,open(folder/f'{name}{w}_{k}.log','w')as err:
                subprocess.run(['taskset','-c',str(cpu),binary,str(w),str(secs)],input=seq,text=True,stdout=out,stderr=err,check=True)
    with concurrent.futures.ThreadPoolExecutor(8)as pool:list(pool.map(work,jobs))
if __name__=='__main__':run('dev',12,2026122500,lambda w:[('/tmp/rad',list(range(6)),.65,'r')])
