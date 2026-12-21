"""Validate paired experiment rows and report aggregate and split effects."""
import csv, math, pathlib, statistics as st, sys, collections
from monitor import walk
def read_file(path):
    with open(path) as f:
        records=list(csv.DictReader(f))
    d={int(r['case']):r for r in records}
    assert len(d)==len(records)
    return d
def sign_p(w,l):
    n=w+l
    return min(1.0,sum(math.comb(n,i) for i in range(min(w,l)+1))*2/2**n)
def summary(source,a,b,ids):
    def sizes(db,col):return [int(db[i][col]) for i in ids]
    pair=[int(a[i]['length'])-int(b[i]['length']) for i in ids]
    win=sum(x>0 for x in pair);loss=sum(x<0 for x in pair)
    print('n',len(ids),'wins/ties/losses',win,pair.count(0),loss,'saved',sum(pair),'p',round(sign_p(win,loss),4))
    for name,db in [('base',a),('new',b)]:
        lengths=sizes(db,'length')
        errors=[int(db[i]['length'])-source[i][0] for i in ids if source[i][0]>=0]
        t=[float(db[i]['seconds']) for i in ids]
        print(name,'mean',round(st.mean(lengths),5),'exact',errors.count(0),'extra',round(st.mean(errors),5) if errors else '-','maxExtra',max(errors,default='-'),'mean/max time',round(st.mean(t),5),max(t),'rss',max(sizes(db,'rss_kib'))/1024)
        if all(int(db[i]['relative'])>=0 for i in ids):
            for fr,to in [('beam','relative'),('relative','rev'),('rev','length')]:
                gains=[int(db[i][fr])-int(db[i][to]) for i in ids]
                print(fr,to,'improved',sum(v>0 for v in gains),'moves',sum(gains))
    print('wins',[i for i,d in zip(ids,pair) if d>0],'losses',[i for i,d in zip(ids,pair) if d<0])
def check(folder,tag,limit,candidate="new"):
    src={}
    for row in (folder/(tag+'.in')).read_text().splitlines():
        i,k,*b=map(int,row.split())
        assert len(b)==25 and i not in src and sorted(b)==list(range(25))
        src[i]=(k,b)
    a,b=(read_file(folder/(tag+'_'+name+'.csv')) for name in ['base',candidate])
    assert a.keys()==b.keys()==src.keys()
    for mode,d in enumerate([a,b]):
        for i,r in d.items():
            k,board=src[i]
            assert int(r['opt'])==k and int(r['mode'])==mode
            assert len(r['path'])==int(r['length']) and 0<float(r['seconds'])
            if k>=0:assert int(r['lower'])<=k<=len(r['path']) and (len(r['path'])-k)%2==0
            assert int(r['length'])<=int(r['rev'])<=int(r['beam'])
            walk(board,r['path'])
        print(tag,mode,'deadline misses',sum(float(r['seconds'])>limit for r in d.values()))
    ids=sorted(src)
    summary(src,a,b,ids)
    groups=([i for i in ids if i<1000],[i for i in ids if 1000<i<2000],[i for i in ids if i>2000]) if limit==5 else (
        [i for i in ids if i in missed],[i for i in ids if i not in missed],
        [i for i in ids if int(a[i]['corner'])<0],[i for i in ids if int(a[i]['corner'])>=0],
        [i for i in ids if a[i]['beam']==b[i]['beam']])
    for g in groups:
        if g:summary(src,a,b,g)
    return src
if __name__=='__main__':
    folder=pathlib.Path(sys.argv[1])
    missed=set(map(int,(folder/'missed.txt').read_text().split()))
    assert len(missed)==42
    pilot=check(folder,'pilot',30)
    quick=check(folder,'quick',5)
    check(folder,'quick',5,'cached')
    print("cached vs uncached, third arm run separately")
    slow,fast=[read_file(folder/('quick_'+n+'.csv')) for n in ('new','cached')]
    summary(quick,slow,fast,sorted(quick))
    assert len(pilot)==60 and len(quick)==84 and missed.issubset(pilot)
    assert len({tuple(board) for _,board in list(pilot.values())+list(quick.values())})==144
