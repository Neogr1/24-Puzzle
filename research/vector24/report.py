"""Audit every development/holdout row. Run from the root of the repository."""
from functools import lru_cache
from statistics import mean
from prep import R,dev,play,sys,csv,Path
from blind import sample
from bounds import get_best
from known import load_known
from policy import learn
from cover import coverage
import spread,mix

@lru_cache(None)
def read(tag):
    files=[R/(tag+'.csv')] if 'saved' in sys.argv else sorted(Path('.').glob(tag+'_[0-7].csv'))
    assert len(files)==(1 if 'saved' in sys.argv else 8),tag
    records=[{k:v.strip() for k,v in r.items()} for f in files for r in csv.DictReader(f.open())]
    records.sort(key=lambda r:(int(r['id']),int(r.get('arm',0))))
    if 'combine' in sys.argv:
        with open(tag+'.csv','w')as f:
            w=csv.DictWriter(f,list(records[0]),lineterminator='\n')
            w.writeheader()
            w.writerows(records)
    return records

def timed(tag,d,ids):
    a=read(tag)
    rows={int(r['id']):r for r in a}
    assert len(a)==len(rows)==len(ids) and set(rows)==set(ids),tag
    for i,r in rows.items():
        b,n,name=d[i]
        s=r['path']
        assert s and play(s,b)==tuple(range(25)) and len(s)>=int(r['lower'])
        assert int(r['expanded'])>0 and int(r['rss_kib'])>0 and float(r['seconds'])>0
        updates=[int(x.split('=')[1]) for x in r['updates'].split()]
        assert updates[-1]==len(s) and all(x>y for x,y in zip(updates,updates[1:]))
        if 'track' in r:
            assert len(r['track'].split())==int(r['began'])
            assert int(r['seed'])>=int(r['four'])>=int(r['opening'])>=len(s)
        if name in ('public','deepcubea496','korf50'):assert len(s)>=n
    return rows

def fixed(tag,d,limits,m,lower=None):
    a=read(tag)
    rows={(int(r['id']),int(r['arm'])):r for r in a}
    assert len(a)==len(rows)==len(limits)*m
    assert set(rows)=={(i,j)for i in limits for j in range(m)}
    for (i,j),r in rows.items():
        if r['path']:
            assert len(r['path'])<limits[i] and play(r['path'],d[i][0])==tuple(range(25))
        assert float(r['seconds'])>=0 and int(r['expanded'])>=0
        if not int(r['expanded']):assert lower is not None and lower[i]==limits[i] and not r['path']
    print(tag,'attempts',len(rows),'witnesses',sum(bool(r['path'])for r in a))
    return rows

def budget(a):
    late=sum(float(r['seconds'])>5 for r in a.values())
    over=sum(int(r['rss_kib'])>2097152 for r in a.values())
    return (late,over,max(float(r['seconds'])for r in a.values()),max(int(r['rss_kib'])for r in a.values()))

def calibration():
    d=dev()
    rest=[i for i,v in d.items()if v[2]=='residual']
    for tag in ['vbase1','vsave1','vsave2','vbase2','labels','blend','band','merge','mixwide','union']:
        rows=timed(tag,d,d)
        miss=[i for i in rows if len(rows[i]['path'])>d[i][1]]
        print(tag,'total',sum(len(r['path'])for r in rows.values()),'passes',sum(int(r['passes'])for r in rows.values()),'limits',budget(rows),'miss',miss)
    kernels=[]
    for tag,ids,n in [('kernel',rest,5),('kernel2',rest,5),('route',d,12),('palette',mix.chosen,56),('retry',d,8),('span',spread.ids,24),('broad',d,9)]:
        table=fixed(tag,d,{k:d[k][1]+2 for k in ids},n)
        if tag.startswith('kernel'):kernels.append(table)
    for i in rest:
        assert len({(t[i,j]['path'],t[i,j]['expanded'])for t in kernels for j in range(5)})==1
    for j,lag in enumerate([0,1,4,12,32]):
        print('lag',lag,'nodes/round',sum(int(kernels[0][i,j]['expanded'])for i in rest),
              'seconds',[round(sum(float(t[i,k]['seconds']) for i in rest),6)for t,k in zip(kernels,[j,4-j])])
    learn(read('labels'),read('route'))
    coverage(read)
    assert (R/'union.cfg').read_bytes()==(R/'chosen.cfg').read_bytes()

def compare(d,a,b):
    assert set(a)==set(b)
    for r in [a,b]:
        print('limits',budget(r),'nodes',sum(int(x['expanded'])for x in r.values()))
    for name in ['public','residual','uniform','walk80','walk300','md96','new','all']:
        ids=sorted(i for i in a if name=='all' or d[i][2]==name or (name=='new' and i>=101000))
        if not ids:continue
        x,y=[[len(r[i]['path'])for i in ids]for r in (a,b)]
        diff=[m-n for m,n in zip(x,y)]
        print(name,len(ids),round(mean(x),6),round(mean(y),6),'W/T/L',sum(q>0 for q in diff),diff.count(0),sum(q<0 for q in diff),'saved',sum(diff))
        if name in ['public','residual']:
            print('match or shorter',[sum(l<=d[i][1]for l,i in zip(v,ids))for v in (x,y)])
    for i in sorted(a):
        x,y=[len(r[i]['path'])for r in (a,b)]
        if x!=y or i in (351,71019):
            print('board',i,x,y,'began',a[i]['began'],b[i]['began'],'updates',a[i]['updates'],'/',b[i]['updates'])

def paired(d,g):
    for t in ('AB','C','D'):
        both=[{i:r for s in t for i,r in timed(v+s,d,g[s]).items()}for v in ['zref','ztrial']]
        print('paired',t)
        compare(d,*both)
        if t=='AB':
            main=both
            for rows in both:
                for j in range(max(int(r['began'])for r in rows.values())):
                    print('pass',j,'started',sum(int(r['began'])>j for r in rows.values()),
                          'improved',sum(any(u.startswith(str(100+j)+'=')for u in r['updates'].split())for r in rows.values()))
    metrics=[]
    for rows in main:
        metrics.append([sum(len(r['path']) for i,r in rows.items()if d[i][2]=='residual'),
                        sum(len(r['path'])!=d[i][1]for i,r in rows.items()if d[i][2]=='public'),
                        sum(len(r['path']) for i,r in rows.items()if i>=101000)])
    ok=all(budget(r)[:2]==(0,0)for r in main)
    print('research screen',metrics,ok and all(y<=x for x,y in zip(*metrics)) and metrics[0]!=metrics[1])
    return main

def wilson(x,n,z=1.96):
    p=x/n
    center=p+z*z/(2*n)
    err=z*((p*(1-p)+z*z/(4*n))/n)**.5
    return tuple(round(100*t/(1+z*z/n),2) for t in (center-err,center+err))

def extra(d,a,b):
    limits=get_best(d,a,b)
    probes=fixed('verify',d,limits,3,{i:int(a[i]['lower'])for i in limits})
    best=limits.copy()
    for (i,j),r in probes.items():
        if r['path']:best[i]=min(best[i],len(r['path']))
    print('strict improvements',[(i,limits[i],n)for i,n in best.items()if n<limits[i]])
    for name in ['uniform','walk80','walk300','md96','new']:
        ids=[i for i in best if name=='new' or d[i][2]==name]
        for rows in (a,b):
            delta=[len(rows[i]['path'])-best[i] for i in ids]
            assert min(delta)>=0 and all(int(rows[i]['lower'])<=best[i]for i in ids)
            print(name,len(ids),'hits',delta.count(0),'Wilson95',wilson(delta.count(0),len(ids)),'average excess',round(mean(delta),6),'max',max(delta),
                  'proved',sum(best[i]==int(rows[i]['lower'])for i in ids))

def known(d):
    public=load_known()
    assert not {b for i,(b,*_) in d.items()if i>=101000}&{v[0]for v in public.values()}
    rows=timed('known',public,public)
    for name,base in [('deepcubea496',0),('korf50',200000)]:
        a={i:r for i,r in rows.items() if public[i][2]==name}
        diff={i-base:len(r['path'])-public[i][1]for i,r in a.items()}
        print(name,len(a),'hits',sum(v==0 for v in diff.values()),'miss',{i:v for i,v in diff.items() if v},
              'mean seconds',round(mean(float(r['seconds'])for r in a.values()),6),'limits',budget(a))
if __name__=='__main__':
    if not __debug__:raise RuntimeError('enable assertions')
    calibration()
    d,g=sample()
    both=paired(d,g)
    if 'partial' not in sys.argv:extra(d,*both)
    if 'partial' not in sys.argv and 'noknown' not in sys.argv:known(d)
