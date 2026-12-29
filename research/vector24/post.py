import random
from report import R,timed,read,compare,fixed,budget,sample,load_known
from prep import data,test_set,newboards,db,rows,md,dev,play,csv
def design():
    d,g=sample()
    used={v[0] for v in d.values()}|{b for _,b,_ in rows}|{b for b,_ in newboards().values()}|{v[0] for v in db.values()}
    old,_=data()
    old.update(test_set(old))
    used|={s[0] for s in old.values()}
    for t in 'GH':
        for row in csv.DictReader((R.parent/'fork24'/('control'+t+'.csv')).open()):
            used.add(play(row['path']))
    known=load_known()
    used|={s[0] for s in known.values()}
    checked=timed('known',known,known)
    lost=sorted(i for i in known if len(checked[i]['path'])>known[i][1])
    d.update({i:v for i,v in known.items()if i not in d})
    a,b=[{i:r for t in 'AB' for i,r in timed(v+t,d,g[t]).items()}for v in ['zref','ztrial']]
    diff=sorted(i for i in a if i>=101000 and len(a[i]['path'])!=len(b[i]['path']))
    for i in diff:d[i]=(d[i][0],min(len(a[i]['path']),len(b[i]['path'])),'previous')
    base=dev()
    other=sorted(set(lost+diff+[71019])-set(base))
    pad=[i for i in sorted(known,key=lambda i:(-known[i][1],i)) if i not in base and i not in other]
    other+=pad[:(-len(other))%16]
    rng=random.Random(781428633)
    groups={'E':[],'F':[],'M':other}
    def assign(ids):
        ids=list(ids)
        rng.shuffle(ids)
        for j,t in enumerate('EF'):groups[t]+=ids[j::2]
    for name in ['public','residual']:assign(sorted(i for i,v in base.items() if v[2]==name))
    assign(other)
    for tag,start in [('fresh',301000),('stress',302000)]:
        ids=range(start,start+32)
        for i in ids:
            while True:
                x=list(range(25));rng.shuffle(x)
                if tuple(x) in used or (tag=='stress' and md(x)<96):continue
                if not sum(v>w for j,v in enumerate(x)if v<24 for w in x[j+1:])%2:break
            used.add(tuple(x))
            d[i]=(tuple(x),None,tag)
        assign(ids)
    for t in 'EF':rng.shuffle(groups[t])
    assert len(set(groups['E']+groups['F']))==112+len(other)
    return d,groups,lost,diff

def evaluate():
    d,g,lost,diff=design()
    a,b=[{i:r for t in 'EF' for i,r in timed(v+t,d,g[t]).items()}for v in ['ubase','uguard']]
    c=timed('initial',d,g['M'])
    print('post',len(a),'limits',budget(a),budget(b),'initial',budget(c))
    base=dev()
    costs=[]
    for name,ids in [('initial48',list(base)),('public12',[i for i in base if base[i][2]=='public']),
                     ('additional',g['M']),('public misses',lost),('previous differences',diff),
                     ('fresh32',[i for i in a if d[i][2]=='fresh']),('stress32',[i for i in a if d[i][2]=='stress']),
                     ('fresh64',[i for i in a if i>=301000])]:
        x,y=[[len(v[i]['path']) for i in ids]for v in (a,b)]
        delta=[l-m for l,m in zip(x,y)]
        print(name,len(ids),sum(x),sum(y),'W/T/L',sum(k>0 for k in delta),delta.count(0),sum(k<0 for k in delta))
        costs.append(sum(delta))
    for i in sorted(a):
        x,y=[len(r[i]['path'])for r in (a,b)]
        if i in c or x!=y:
            print('post',i,d[i][1],x,y,len(c[i]['path'])if i in c else None,b[i]['updates'])
    print('advance',all(budget(r)[:2]==(0,0) for r in (a,b)) and costs[0]>=0 and costs[2]>0 and costs[-1]>=0)
    from spread import ids
    table=fixed('legacy',d,{i:d[i][1]+2 for i in ids},10)
    for i in ids:print('local rank',i,[j for j in range(10) if table[i,j]['path']])
if __name__=='__main__':
    import sys
    if not __debug__:raise RuntimeError('enable assertions')
    if 'prep' in sys.argv:
        d,g,_,_=design()
        for t,ids in g.items():
            with open('post'+t+'.in','w') as f:
                for i in ids:print(i,-1,*d[i][0],file=f)
    else:evaluate()
