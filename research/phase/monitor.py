import csv,glob,sys,collections,statistics,pathlib
def walk(b,path):
    s=list(b)
    for ch in path:
        z=s.index(24)
        q=z+dict(L=-1,R=1,U=-5,D=5)[ch]
        assert 0<=q<25 and abs(q//5-z//5)+abs(q%5-z%5)==1
        s[z],s[q]=s[q],s[z]
    assert s==list(range(25))
def load(pattern,source):
    data={}
    for p in sorted(glob.glob(pattern+'_*.csv')):
        for r in csv.DictReader(open(p)):
            i=int(r['case']);assert i not in data
            goal,b=source[i]
            assert int(r['opt'])==goal
            assert len(r['path'])==int(r['length'])
            if goal!=-1: assert int(r['lower'])<=goal<=len(r['path'])
            walk(b,r['path'])
            data[i]=r
    if data:
        print(pattern,len(data),'exact',sum(r['opt']==r['length'] for r in data.values()),'length mean',round(statistics.mean(len(r['path']) for r in data.values()),3),'sec avg/max',round(statistics.mean(float(r['seconds']) for r in data.values()),3),max(float(r['seconds']) for r in data.values()),'rss MiB',round(max(int(r['rss_kib']) for r in data.values())/1024,1))
        print('stage gains (moves)',*[sum(int(r[a])-int(r[b]) for r in data.values()) for a,b in [('beam','rev'),('rev','length')]],'over30',sum(float(r['seconds'])>30 for r in data.values()))
    return data
if __name__=='__main__':
    source={}
    for line in open(sys.argv[1]):
        i,k,*b=map(int,line.split());assert i not in source and len(b)==25;source[i]=k,b
    runs=[load(p,source) for p in sys.argv[2:]]
    if len(runs)==2:
        a,b=runs
        ids=sorted(a.keys()&b.keys())
        if not ids:sys.exit()
        for stage in ('beam','rev','length'):
            delta={i:int(a[i][stage])-int(b[i][stage]) for i in ids}
            print(stage,'W/T/L',sum(v>0 for v in delta.values()),sum(v==0 for v in delta.values()),sum(v<0 for v in delta.values()),'savings',sum(delta.values()))
        for r in (a,b):
            extra=[int(r[i]['length'])-source[i][0] for i in ids if source[i][0]>=0]
            print('exact errors',collections.Counter(extra),round(statistics.mean(extra),4) if extra else '')
        for i in ids:
            if delta[i]:print(i,*[r[i][k] for r in (a,b) for k in ('beam','rev','length')],source[i][0])
