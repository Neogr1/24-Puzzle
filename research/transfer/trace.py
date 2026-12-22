from probe_report import out,cases,opt,replay,csv,sys
def rows():
    hits={}
    for name in ('wide','residual','diverse'):
        for r in csv.DictReader(open(out/(name+'.csv'))):
            i=int(r['case']);t=int(r['variant'])
            if i not in opt or len(r['path'])!=opt[i]:continue
            if t not in (3,4,8,11,13,15) or (i==1014 and name!='diverse'):continue
            if name!='residual' and t>=11:continue
            val=tuple(int(r[k])for k in ('width','variant','first','period'))+(r['path'],)
            hits[i]=min(hits.get(i,val),val)
    for i,(w,t,f,p,seq)in sorted(hits.items()):
        u,b=cases[i]
        yield i,u,*b,t,f,p,w,seq
def verify(paths):
    records={}
    target=out/'trace.csv'
    for p in paths or [target]:
        for r in csv.DictReader(open(p)):
            i=int(r['case']);key=i,int(r['penalty'])>0
            assert key not in records
            records[key]=r
    assert len(records)==2*len(list(rows()))
    for i,u,*b in rows():
        a=records[i,False];s=records[i,True]
        assert b[-1]==s['path'] and int(s['lost'])==0
        for r in (a,s):
            assert b[-5:-1]==[int(r[k])for k in ('variant','first','period','width')]
            if r['path']:
                replay(cases[i][1],r['path']);assert len(r['path'])==opt[i]
        print('trace',i,'lost',a['lost'],'unpenalized solved',bool(a['path']),'diverse length',len(s['path']))
    if paths:
        with open(target,'w')as f:
            wr=csv.DictWriter(f,list(a),lineterminator='\n')
            wr.writeheader();wr.writerows(records[k]for k in sorted(records))
if __name__=='__main__':
    if sys.argv[1:]==['--input']:
        for r in rows():print(*r)
    else:verify(sys.argv[1:])
