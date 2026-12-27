import csv,glob,statistics as st,sys,random,math
from data import archive,play
def read(name):
    parts=sorted(glob.glob(name+'_[0-9].csv'))
    if not parts:parts=[name+'.csv']
    return [r for p in parts for r in csv.DictReader(open(p))]
def bind(name,n):
    a=read(name)
    assert len(a)==n,(name,len(a))
    with open(name+'.csv','w')as out:
        w=csv.DictWriter(out,fieldnames=list(a[0]),lineterminator='\n')
        w.writeheader();w.writerows(sorted(a,key=lambda r:tuple(int(r.get(k,0))for k in ('id','arm','schedule'))))
    return a
def describe(a,board):
    for arm in sorted(set(int(r['arm'])for r in a)):
        g=[r for r in a if int(r['arm'])==arm]
        for r in g:
            i=int(r['id']);b,seq,d=board[i]
            if r['path']:
                assert play(r['path'],b)==tuple(range(25)) and len(r['path'])<=len(seq)
        ok=[int(r['id']) for r in g if r['path']]
        print(arm,len(g),'hits',len(ok),'unique',len(set(ok)),'expanded',sum(int(x['expanded'])for x in g))
def gap(a,ids):
    a=[r for r in a if int(r['id']) in ids]
    g=[r for r in a if int(r['lost'])]
    print('total',len(a),'lost',len(g),'by40',sum(int(r['lost'])<=40 for r in g))
    if g:
        print('loss depth median',st.median(int(r['lost']) for r in g),'gap median',st.median(int(r['gap']) for r in g),'<=512',sum(int(r['gap'])<=512 for r in g),'<=1024',sum(int(r['gap'])<=1024 for r in g),'pdb favor/equal/against',*[sum((int(r['pdbgap'])>0)-(int(r['pdbgap'])<0)==k for r in g)for k in [-1,0,1]])
        assert min(int(r['gap']) for r in g)>=0
        print('gap >4096',sum(int(r['gap'])>4096 for r in g))
if __name__=='__main__':
    data=archive()
    for name in sys.argv[1:]:
        a=read(name);print(name);describe(a,data)
        if name in ('gaps','rest'):gap(a,set(data))
