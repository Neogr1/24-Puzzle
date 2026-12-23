from route import corpus,check,summary,Path,csv,statistics
from residual import selected,best
from score import sign,replay
from pilot import rows,kind
from holdout import evaluate
from inputs import ROOT
from collections import Counter
import sys
out=ROOT/'benchmarks/relative_route'
def diagnostics(files):
    target=out/'probes.csv'
    inputs={i:(u,b)for i,u,*b in selected()}
    assert len(inputs)==20
    data={}
    options=[(181,0),(0,0),(-3,0),(-6,0),(4,0),(8,0),(0,12),(0,16),(0,24),(0,32),(3,16),(5,24)]
    for f in files or [target]:
        for r in csv.DictReader(open(f)):
            i,w,g,a,p=k=tuple(int(r[x])for x in ('case','width','group','first','period'))
            assert k not in data
            u,b=inputs[i]
            if r['path']:
                replay(b,r['path'])
                assert len(r['path'])<u and (u-len(r['path']))%2==0
                if i<=1050:assert len(r['path'])==u-2
            data[k]=r
    assert set(data)=={(i,w,g,a,p) for i in inputs for w in (2048,6144)for g in range(4)for a,p in options}
    if files:
        with open(target,'w')as f:
            wr=csv.DictWriter(f,list(next(iter(data.values()))),lineterminator='\n')
            wr.writeheader();wr.writerows(data[k]for k in sorted(data))
    for w in (2048,6144):
        for g in range(4):
            valid=[(k,r)for k,r in data.items()if k[1:3]==(w,g)]
            hits=Counter(k[0]for k,r in valid if r['path'])
            print(w,g,'hits',sum(hits.values()),'distinct',len(hits),sorted(hits),'median sec',round(statistics.median(float(r['seconds'])for k,r in valid),4))
    wins=Counter(k[1:]for k,r in data.items()if r['path'])
    print('best settings',wins.most_common(6))
    for i in inputs:
        paths=[r['path']for k,r in data.items()if k[0]==i and r['path']]
        if paths:print('improved',i,'original',inputs[i][0],'best previous',best.get(i-2000,inputs[i][0]-2),'now',min(map(len,paths)))
def compare():
    inputs={i:b for i,u,*b in corpus()}
    d=check([out/f'route_{m}.csv'for m in [29,30]],inputs,[29,30],walk_ids=False)
    summary(d)
    env=list(csv.DictReader(open(out/'env.csv')))
    assert len(env)==19 and len({r['revision']for r in env})==1
    print('setup',statistics.mean(float(r['load5_s'])for r in env))
    pilot=check([ROOT/f'benchmarks/relative_transfer/pilot_{m}.csv'for m in [12,23,25]],{i:b for i,u,*b in rows()},[12,23,25])
    paired={i:{12:p[12],23:p[23],**d[i+2000]}for i,p in pilot.items()}
    for m in [29,30]:
        evaluate(paired,m)
        print(m,'peak worker MiB',max(int(p[m]['rss_kib'])for p in d.values())/1024)
    def branch(r):
        return 'long' if int(r['relative'])>=110 else 'plateau' if r['beam']==r['relative'] else 'ordinary'
    for label,pool in [('public',[i for i in inputs if i<=496]),('korf',[i for i in inputs if 1000<i<=1050]),('pilot',[i+2000 for i in pilot]),('new',[i for i in inputs if 5000<i<6000])]:
        for b in ['all','long','plateau','ordinary']:
            ids=[i for i in pool if b=='all'or branch(d[i][30])==b]
            if not ids:continue
            delta=[int(d[i][29]['length'])-int(d[i][30]['length'])for i in ids]
            w,l=sum(x>0 for x in delta),sum(x<0 for x in delta)
            print(label,b,len(ids),w,delta.count(0),l,sum(delta),'p',sign(w,l),'changes',[(i,x)for i,x in zip(ids,delta)if x])
        if label=='new':
            for m in (29,30):
                print('new',m,'length',statistics.mean(int(d[i][m]['length']) for i in pool),'gap',statistics.mean(int(d[i][m]['length'])-int(d[i][m]['lower'])for i in pool))
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    if sys.argv[1:]==['--paired']:compare()
    elif sys.argv[1:]:diagnostics(sys.argv[1:])
    else:diagnostics([]);compare()
