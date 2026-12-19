"""Offline bounds from verified development paths. Do not use as solver input."""
from pathlib import Path
from score_corner import repo,boards,check,replay
import csv,sys
def read(path):
    with path.open() as f:yield from csv.DictReader(f)
def merge(base,docs,dest):
    boards_by_id=boards(base,'uniform4096')
    bounds={int(a['id']):(int(a['lower']),int(a['upper'])) for a in read(base/'bounds.csv') if int(a['id'])<=2048}
    check(len(bounds)==2048,'development corpus')
    records={}
    def update(i,lower,path,src):
        check(i in bounds and lower<=len(path) and replay(boards_by_id[i],path),(src,i))
        lo,hi=bounds[i]
        if i in records:
            prior,old,source=records[i]
            if len(old)<=len(path):path,src=old,source
            lower=max(lower,prior)
        check(lo<=max(lo,lower)<=len(path)<=hi and (len(path)-lo)%2==0,(i,src))
        records[i]=(max(lo,lower),path,src)
    def report(name):
        print(name,'lower sum',sum(x[0] for x in records.values()),'upper sum',sum(len(x[1]) for x in records.values()),'exact',sum(x[0]==len(x[1]) for x in records.values()))
    for a in read(base/'witnesses.csv'):
        i=int(a['case'])
        if i in bounds:
            check(len(a['path'])==bounds[i][1],i)
            update(i,bounds[i][0],a['path'],'base')
    check(len(records)==2048,'witnesses')
    report('uniform')
    corner={int(a['id']):a for a in read(docs/'corner-summary.csv')}
    for a in read(docs/'corner-best.csv'):
        i=int(a['case'])
        check(len(a['path'])==int(corner[i]['merged_U']),i)
        update(i,int(corner[i]['merged_L']),a['path'],'corner')
    report('corner')
    touched=set()
    for name in ['long','timing','fixed']:
        seen=set()
        for a in read(docs/(name+'-raw.csv')):
            i=int(a['case']);k=(i,a['mode'])
            check(k not in seen,k);seen.add(k);touched.add(i)
            update(i,int(a['lower']),a['path'],name+'/'+a['mode'])
        check(len(seen)==256,name)
        report(name)
    dest.mkdir(exist_ok=True,parents=True)
    hard=sorted(i for i,(lo,_,_) in records.items() if lo>=100)
    check(len(hard)==253,'frozen hard set')
    with (dest/'hard253.txt').open('w') as f:
        for i in hard:print(i,-1,*boards_by_id[i],file=f)
    check(boards(dest,'hard253')=={i:boards_by_id[i] for i in hard},'round trip')
    with (dest/'segment-records.csv').open('w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['id','lower','upper','path_source','path'])
        for i in sorted(set(hard)|touched):
            lo,path,src=records[i]
            w.writerow([i,lo,len(path),src,path])
    print('unique',len(touched))
    for k in [100,110,120]:
        print('distance >=',k,'before',sum(lo>=k for lo,hi in bounds.values()),sum(hi>=k for lo,hi in bounds.values()),'after',sum(lo>=k for lo,path,src in records.values()),sum(len(path)>=k for lo,path,src in records.values()))
if __name__=='__main__':
    merge(repo/'benchmarks/uniform',repo/'docs/research',Path(sys.argv[1]) if len(sys.argv)>1 else Path('fixed-output'))
