from assess import inputs,read,play,merge,R
import sys,os

def refs(d):
    res={}
    for t in ('old','new'):
        for k in 'AB':
            for r in read(t+k):
                i=int(r['id'])
                if i>=71000:
                    res[i]=min(res.get(i,d[i][1] or 181),len(r['path']))
    assert len(res)==96
    return res
def check_extra(d):
    def fixed(n,j):
        return {int(r['id']):(r['path'],int(r['expanded']))for r in read(n)if int(r['arm'])==j}
    a=fixed('sync',0)
    assert len(a)==36 and a==fixed('local',6)
    print('fixed direction equivalence',len(a),sum(x[1]for x in a.values()))
    pool=set()
    for n,j in [('turn',7),('turn',6),('turn',8),('local',0),('mask',1),('mask',0)]:
        saved={i for i,(p,_)in fixed(n,j).items() if p and len(p)<=d[i][1]}
        print(n,j,'recovers',len(saved),'new',sorted(saved-pool))
        pool|=saved
    print('union without deadline',len(pool))
    prev={10043,10257,20064,20227,40225,40272,40297,40323,40424}
    print('prior nine',len(pool&prev))
    ref=refs(d)
    rows=read('challenge')
    assert len(rows)==288
    assert {(int(r['id']),int(r['arm']))for r in rows}=={(i,j)for i in ref for j in range(3)}
    counts=0
    best=dict(ref)
    for r in rows:
        i=int(r['id']);p=r['path']
        if not p:continue
        assert play(p,d[i][0])==tuple(range(25)) and len(p)<ref[i]
        best[i]=min(best[i],len(p));counts+=1
    print('extra successes',counts,'improved',[(i,ref[i],best[i]) for i in sorted(ref) if best[i]<ref[i]])
    for t in ['old','new']:
        rows=read(t+'A')+read(t+'B')
        paths={int(r['id']):r for r in rows}
        for cat in ['uniform','walk80','walk300','md90','unseen']:
            ids=[i for i in best if cat=='unseen' or d[i][2]==cat]
            delta=[len(paths[i]['path'])-best[i] for i in ids]
            proven=[i for i in ids if best[i]==int(paths[i]['lower'])]
            print(t,cat,'match',delta.count(0),'excess',sum(delta),'max',max(delta),'bound matches',sum(len(paths[i]['path'])==best[i]for i in proven),'of',len(proven))
        if t=='new':
            for label,ids in [('all 144',paths),('residual',[i for i in paths if d[i][2]=='residual'])]:
                for j in range(6):
                    def improved(row):
                        # The updates field cannot identify the fourth-pass length.
                        # Count improvements only, never infer a start from a length.
                        return any(s.startswith(str(100+j)+'=')for s in row['updates'].split())
                    print(label,j,'improved',sum(improved(paths[i])for i in ids))
if __name__=='__main__':
    d=inputs()
    if 'prep' in sys.argv:
        with open('challenge.in','w')as out:
            for i,lim in sorted(refs(d).items()):print(i,lim,*d[i][0],file=out)
    else:
        if 'combine' in sys.argv:
            merge('sync');merge('challenge')
        if 'saved' in sys.argv:os.chdir(R)
        check_extra(d)
