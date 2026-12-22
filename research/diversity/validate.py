"""Verify every move, model label and reference length, then write combined CSV."""
from corpus import corpus
from score import replay,sign
import collections,csv,sys,statistics
from pathlib import Path
def validate(folder,edges=False,build=corpus,cross=False):
    inputs={i:(k,b) for i,k,*b in build()}
    assert len(inputs)==(960 if cross else 800 if edges else 640)
    subsets=[('public',1,496),('Korf',1001,1050),('random',4001,4094)]
    if edges or cross:subsets.append(('new160',5001,5160))
    tests=[('edges',[9,17,18,19],5)] if edges else [('long',[11,12],30),('short',[9,14,15,16],5)]
    if cross:
        subsets.append(('fresh160',6001,6160))
        tests=[('cross',[19,21,22,23],5)]
    for name,arms,limit in tests:
        pairs=collections.defaultdict(dict)
        for path in sorted(folder.glob(name+'_*.csv')):
            for r in csv.DictReader(path.open()):
                i,m=int(r['case']),int(r['mode'])
                assert m in arms and m not in pairs[i]
                k,b=inputs[i]
                replay(b,r['path'])
                size=len(r['path'])
                assert k==int(r['opt']) and size==int(r['length'])
                assert int(r['lower'])<=size<=int(r['rev'])<=int(r['relative'])<=int(r['beam'])
                if k>=0:assert int(r['lower'])<=k<=size and (size-k)%2==0
                assert 0<float(r['seconds'])<limit+5
                pairs[i][m]=r
        assert pairs.keys()==inputs.keys() and all(set(g)==set(arms) for g in pairs.values())
        with (folder/(name+'.csv')).open('w') as f:
            w=csv.DictWriter(f,list(pairs[1][arms[0]]),lineterminator='\n')
            w.writeheader()
            for i in sorted(inputs):w.writerows(pairs[i][m] for m in arms)
        for title,lo,hi in subsets:
            ix=list(range(lo,hi+1))
            print(title,limit,'seconds')
            for m in arms:
                rows=[pairs[i][m] for i in ix]
                t=[float(r['seconds']) for r in rows]
                length=[int(r['length']) for r in rows]
                err=[int(r['length'])-int(r['opt']) for r in rows if int(r['opt'])>=0]
                print(m,'n',len(ix),'exact',err.count(0) if err else 'n/a','extra',sum(err) if err else 'n/a','mean length',round(statistics.mean(length),5),'avg s',round(statistics.mean(t),4),'max s',max(t),'late',sum(v>limit for v in t))
                if m!=arms[0]:
                    d=[int(pairs[i][arms[0]]['length'])-int(pairs[i][m]['length']) for i in ix]
                    w,l=sum(v>0 for v in d),sum(v<0 for v in d)
                    print('vs',arms[0],'W/T/L',w,d.count(0),l,'saved',sum(d),'sign p',sign(w,l))
if __name__=='__main__':validate(Path(sys.argv[1]))
