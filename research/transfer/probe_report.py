from sample import selected,out,ROOT
from score import replay
from inputs import all_inputs
from pathlib import Path
import csv,sys,collections,statistics as st
cases={i:(u,b)for i,u,*b in selected()}
opt={i:k for i,k,*_ in all_inputs()if i<=1050}
prev={}
for r in csv.DictReader(open(ROOT/'benchmarks/relative_cross/compact_4.csv')):
    i=int(r['case'])
    prev[i]=min(prev.get(i,200),int(r['length']))
def audit(name,paths):
    dual=name=='dual'
    expected={(t,f,p,w,i)for i in cases for t in range(24 if dual else 9)
              for f,p in ([(0,0),(0,16),(0,28),(181,0),(-6,0),(6,0)] if dual else [(0,0),(0,12),(0,20),(0,24),(0,32),(181,0),(-5,0),(5,0)])
              for w in [2048 if dual else 3072]}
    if name=='wide':
        expected={(t,f,p,w,i)for i in cases if i<=1050 for w in (8192,16384)
                  for t in (0,3,4,8,9,10)if w==8192 or t!=10
                  for f,p in [(0,16),(0,24),(0,28),(0,32),(-3,0),(-5,0),(-6,0),(-8,0),(5,0),(181,0)]}
    if name=='residual':
        expected={(t,f,p,w,i) for i in (143,1048) for w in (12288,24576,40960)
                  for t in (3,4,8,11,12,13,14,15)
                  for f,p in [(0,12),(0,20),(0,24),(0,32),(181,0),(0,0),(-1,0),(-3,0),(-5,0),(-8,0),(4,0),(12,0)]}
    if name=='scale':
        expected={(t,f,p,w,i)for i in cases if i<=1050
                  for w in (512,1024,2048,3072,4096,5120,6144,7168,8192,10240,12288,14336,16384)
                  for t,f,p in [(11,4,0),(4,181,0),(8,-3,0),(8,-8,0),(4,0,24),(15,0,0),(10,-3,0),(3,-5,0),(9,-6,0)]}
    dest=out/(name+'.csv')
    data={}
    for fn in paths or [dest]:
        for r in csv.DictReader(open(fn)):
            t,f,p,w,i=key=tuple(int(r[x]) for x in ('variant','first','period','width','case'))
            assert key in expected and key not in data
            u,b=cases[i]
            assert int(r['upper'])==u and float(r['seconds'])>0
            if r['path']:
                replay(b,r['path'])
                assert opt.get(i,0)<=len(r['path'])<u and (u-len(r['path']))%2==0
            data[key]=r
    assert set(data)==expected
    if paths:
        with open(dest,'w')as fp:
            wr=csv.DictWriter(fp,list(next(iter(data.values()))),lineterminator='\n')
            wr.writeheader();wr.writerows(data[k]for k in sorted(data))
    print(name,len(data))
    for t in sorted(set(j//2 if dual else j for j,*_ in data)):
        rows=[r for (j,*_),r in data.items() if (j//2 if dual else j)==t]
        success=[r for r in rows if r['path']]
        print(t,'improvements',len(success),'cases',sorted(set(int(r['case'])for r in success)),'median seconds',round(st.median(float(r['seconds'])for r in rows),4))
    for i,(u,b)in cases.items():
        hits=[r for (*_,j),r in data.items()if i==j and r['path']]
        if hits:
            k=min(len(r['path'])for r in hits)
            if name=='scale':
                wins=[r for r in hits if len(r['path'])==k]
                first=min(wins,key=lambda r:int(r['width']))
                print('min tested width',i,first['width'],'pass',first['variant'],first['first'],first['period'],
                      'success widths',sorted(set(int(r['width'])for r in wins)))
            print(i,'upper',u,'opt or prior',opt.get(i,prev.get(i)),'new best',k,'variants',sorted(set(int(r['variant']) for r in hits if len(r['path'])==k)))
if __name__=='__main__':
    if len(sys.argv)>1:audit(sys.argv[1],sys.argv[2:])
    else:
        for arm in ('dual','diverse','wide','residual','scale'):audit(arm,[])
