from assess import *
import os
def public(d):
    ids=[k for k in d if d[k][2]=='public']
    with open('pub.in','w')as f:print(351,110,*d[351][0],file=f)
    for offset,tag in [(0,'C'),(5,'D')]:
        with open('pub'+tag+'.in','w')as f:
            for k in ids[offset:]+ids[:offset]:print(k,-1,*d[k][0],file=f)
def audit(d):
    rows=read('follow')
    assert len(rows)==15 and set(int(x['arm']) for x in rows)==set(range(15))
    hits=[]
    for r in rows:
        p=r['path']
        assert int(r['id'])==351
        if p:
            assert len(p)==108 and play(p,d[351][0])==tuple(range(25))
            hits.append(int(r['arm']))
    print('351 successes',sorted(hits))
    for tag in ['oldC','newC','oldD','newD']:
        rows=read(tag)
        assert len(rows)==12 and {int(r['id'])for r in rows}=={i for i in d if d[i][2]=='public'}
        missed=[]
        for r in rows:
            i=int(r['id']);p=r['path']
            assert play(p,d[i][0])==tuple(range(25)) and len(p)>=d[i][1]
            if len(p)>d[i][1]:missed.append((i,len(p)-d[i][1]))
        print(tag,'match',12-len(missed),'miss',sorted(missed),'peak s',max(float(r['seconds'])for r in rows),'peak KiB',max(int(r['rss_kib'])for r in rows))
if __name__=='__main__':
    d=inputs()
    if 'prep' in sys.argv:public(d)
    else:
        if 'combine' in sys.argv:
            for n in ['follow','oldC','newC','oldD','newD']:merge(n)
        if 'saved' in sys.argv:os.chdir(R)
        audit(d)
