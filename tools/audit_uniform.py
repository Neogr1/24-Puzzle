"""Replay direct witnesses, intersect bounds, and write a reproducible evaluation suite."""
import csv,random,statistics,sys,hashlib
from collections import Counter
from pathlib import Path
from uniform24 import generate,parity
from score_long_hard import repo,replay
from score_budget import fields
def check(ok,msg):
    if not ok:raise ValueError(msg)
def md(b):
    return sum(abs(t//5-i//5)+abs(t%5-i%5) for i,t in enumerate(b) if t!=24)
def render(ids,boards):
    return '# id reference_unknown=-1 tiles[25], blank=24\n'+''.join(' '.join(map(str,(i,-1,*boards[i])))+'\n' for i in sorted(ids))
def load(root,boards):
    root=Path(root);rows={}
    digest=hashlib.sha256(render(boards,boards).encode()).hexdigest()
    for f in root.rglob('input.sha256'):check(f.read_text().split()[0]==digest,f)
    for f in sorted(root.rglob('5_*.csv')):
        with f.open() as fp:
            for line in csv.reader(fp):
                check(len(line)==len(fields),f)
                r=dict(zip(fields,line))
                i=int(r['case']);m=r['mode'];key=(i,m)
                check(key not in rows and i in boards and m in ('rev8','warm'),key)
                check(r['ref']=='-1' and r['budget']=='5',key)
                p=r['path'];b=list(boards[i])
                check(bool(p)==bool(int(r['found'])) and len(p)==int(r['length']),key)
                if p:check(replay(b,p) and len(p)>=md(b) and (len(p)-md(b))%2==0,key)
                check(0<=int(r['lower']) and float(r['elapsed'])>0,key)
                rows[key]=r
    check(len(rows)==len(boards)*2,'incomplete')
    return rows
def bounds(boards,rows):
    result={}
    for i,b in boards.items():
        a,w=[rows[i,m] for m in ('rev8','warm')]
        check(a['cpu']!=w['cpu'],i)
        lo=max(md(b),int(a['lower']),int(w['lower']))
        lo+=(lo-md(b))%2
        paths=[r['path'] for r in [a,w] if r['path']]
        check(bool(paths),i)
        hi=min(map(len,paths))
        check(lo<=hi,i)
        result[i]=(lo,hi)
    return result
def select(boards,lim):
    # IDs are independent of measured difficulty. Use the first half for tuning.
    dev=list(range(1,2049));test=list(range(2049,4097))
    ordered=sorted(dev,key=lambda i:(lim[i][1],lim[i][0],i))
    shift=random.Random(240496).randrange(496)
    quick=[ordered[(j*len(dev)+shift)//496] for j in range(496)]
    hard=[i for i in dev if lim[i][0]>=100]
    return {'uniform4096':list(boards),'quick496':quick,'hard100':hard,'test2048':test}
def report(name,ids,lim,boards):
    lower=[lim[i][0] for i in ids];upper=[lim[i][1] for i in ids]
    print(name,len(ids),'mean MD',round(statistics.mean(md(boards[i]) for i in ids),3),'mean bounds',round(statistics.mean(lower),3),round(statistics.mean(upper),3),'exact',sum(x==y for x,y in zip(lower,upper)))
    for t in [80,85,90,95,100,105,110,115,120]:
        print(t,sum(x>=t for x in lower),sum(x>=t for x in upper))
def main(root,dest):
    old=repo/'benchmarks/deepcubea496.txt'
    boards=dict(generate(old));rows=load(root,boards);lim=bounds(boards,rows)
    dest=Path(dest);dest.mkdir(exist_ok=True,parents=True)
    sets=select(boards,lim)
    for name,ids in sets.items():
        check(len(set(ids))==len(ids),name)
        (dest/(name+'.txt')).write_text(render(ids,boards))
        report(name,ids,lim,boards)
    with (dest/'bounds.csv').open('w') as fp:
        w=csv.writer(fp,lineterminator='\n')
        w.writerow(['id','lower','upper','rev8_length','warm_length','quick'])
        for i in boards:
            w.writerow([i,*lim[i],*[rows[i,m]['length'] for m in ('rev8','warm')],int(i in sets['quick496'])])
    for m in ('rev8','warm'):
        a=[rows[i,m] for i in boards];u=[int(r['length']) for r in a if int(r['found'])]
        print(m,len(u),statistics.mean(u),max(float(r['elapsed']) for r in a))
if __name__=='__main__':main(*sys.argv[1:])
