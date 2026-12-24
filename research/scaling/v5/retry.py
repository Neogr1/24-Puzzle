from evaluate import *
from bench import replay
import concurrent.futures,subprocess
def repeat(job):
    cpu,(w,i,b,d,n)=job
    seq=(' '.join(map(str,[i,1,*b]))+'\n')*2
    result=subprocess.run(['taskset','-c',str(cpu),'/tmp/next',str(w),'4.70'],input=seq,text=True,capture_output=True,check=True)
    out=[]
    for r in csv.DictReader(result.stdout.splitlines()):
        replay(b,r['path'],w)
        assert int(r['length'])==len(r['path']) and float(r['seconds'])<=5
        out.append([w,i,d,n,r['length'],r['seconds'],r['path']])
    assert len(out)==2
    return out
jobs=[]
for w in (6,7):
    b,d=read(w)
    for folder in ('next','extra'):
        for r in csv.DictReader(open(f'{folder}/compare{w}.csv')):
            i=int(r['index']);n=int(r['student'])
            if n<d[i]:jobs.append((w,i,b[i],d[i],n))
with open('retry.csv','w')as f,concurrent.futures.ThreadPoolExecutor(8)as pool:
    print('width,index,public,first,repeat,seconds,path',file=f)
    for group in pool.map(repeat,[(j%8,x)for j,x in enumerate(jobs)]):
        for row in group:print(*row,sep=',',file=f)
