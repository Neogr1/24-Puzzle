"""Exploratory second pilot: smaller initial widths + expanded-state tabu."""
import csv, sys, subprocess, os, concurrent.futures
from pathlib import Path
from bench import replay
def run(binary,folder):
    cpus=sorted(os.sched_getaffinity(0))
    jobs=[]
    for j,w in enumerate((6,7)):
        rows=list(csv.DictReader(open(folder/f'input{w}.csv')))
        for k in range(3):
            seq=''.join(f"{r['case']} {arm} {r['board']}\n" for r in rows[k::3] for arm in (4+int(r['case'])%2,5-int(r['case'])%2))
            jobs.append((w,k,seq,cpus[(j*3+k)%len(cpus)]))
    def work(job):
        w,k,seq,cpu=job
        with open(folder/f'tabu{w}_{k}.csv','w')as out, open(folder/f'tabu{w}_{k}.log','w')as err:
            subprocess.run(['taskset','-c',str(cpu),binary,str(w),'5'],input=seq,text=True,stdout=out,stderr=err,check=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=6)as e:list(e.map(work,jobs))
if __name__=='__main__':run(sys.argv[1],Path(sys.argv[2]))
