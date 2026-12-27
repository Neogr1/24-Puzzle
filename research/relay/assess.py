from inputs import inputs,split,db,R
from data import play
from look import read
from pathlib import Path
import csv,sys,statistics as st
def merge(tag):
    records=read(tag)
    assert records
    with open(tag+'.csv','w') as f:
        w=csv.DictWriter(f,list(records[0]),lineterminator='\n')
        w.writeheader()
        for row in records:
            if "updates" in row:row["updates"]=row["updates"].strip()
        w.writerows(sorted(records,key=lambda r:(int(r['id']),int(r.get('arm',0)))))
conf={'trace':'trace','sweep':'screen','turn':'turn','focuswide':'target','mask':'mask','local':'braid'}
def experiments(d):
    hard={k for k in d if d[k][2]=='residual'}
    for tag,c in conf.items():
        ids={'trace':{60002},'focuswide':{60002,10043,20227}}.get(tag,hard)
        cfg=list(open(c+'.cfg'))
        a=read(tag)
        assert len(a)==len(ids)*len(cfg)
        data={(int(r['id']),int(r['arm'])):r for r in a}
        assert set(data)=={(i,j) for i in ids for j in range(len(cfg))}
        total=set()
        print(tag)
        for j in range(len(cfg)):
            saved=set()
            nodes=0
            for i in sorted(ids):
                r=data[i,j];p=r['path'];b,ref,_=d[i]
                nodes+=int(r['expanded'])
                if p:
                    assert play(p,b)==tuple(range(25))
                    assert len(p)<ref+2+int(cfg[j].split()[4])
                    if len(p)<=ref:saved.add(i)
            print(j,len(saved),nodes,sorted(saved))
            total|=saved
        print('union',len(total))
def results(d):
    groups=split(d)+[[60002]]
    both=[]
    for t in ['old','new']:
        res={}
        for k,g in zip('ABF',groups):
            rows=read(t+k)
            assert len(rows)==len(g) and {int(r['id'])for r in rows}==set(g)
            for r in rows:
                i=int(r['id']);p=r['path'];b,ref,name=d[i]
                assert p and play(p,b)==tuple(range(25)) and len(p)>=int(r['lower'])
                assert name!='public' or len(p)>=ref
                assert int(r['expanded'])>0 and float(r['seconds'])>0
                assert len(p)==int(r['updates'].split()[-1].split('=')[1])
                res[i]=r
        assert res.keys()==d.keys()
        print(t,len(res),'peak seconds',max(float(r['seconds'])for r in res.values()),'late',sum(float(r['seconds'])>5 for r in res.values()),'peak KiB',max(int(r['rss_kib'])for r in res.values()),'nodes',sum(int(r['expanded']) for r in res.values()))
        both.append(res)
    for name in ['residual','public','focus','uniform','walk80','walk300','md90','unseen','all']:
        ids=[i for i in d if d[i][2]==name or (name=='unseen' and i>=71000)or name=='all']
        x,y=[[len(res[i]['path'])for i in ids]for res in both]
        diff=[a-b for a,b in zip(x,y)]
        print(name,len(ids),round(st.mean(x),4),round(st.mean(y),4),'W/T/L',sum(q>0 for q in diff),diff.count(0),sum(q<0 for q in diff),'saved',sum(diff))
        if name in ('residual','public','focus'):
            for z in [x,y]:print('<=reference',sum(m<=d[i][1]for m,i in zip(z,ids)),'max excess',max(m-d[i][1] for m,i in zip(z,ids)))
        if name=='all':
            for i,a,b in zip(ids,x,y):
                if a!=b:print(i,a,b,both[1][i]['updates'].split()[-1])
if __name__=='__main__':
    if not __debug__:raise RuntimeError('enable assertions')
    d=inputs()
    if 'combine' in sys.argv:
        for n in list(conf)+[t+g for t in ['old','new']for g in 'ABF']:merge(n)
    if 'saved' in sys.argv:
        import os
        os.chdir(R)
    experiments(d);results(d)
