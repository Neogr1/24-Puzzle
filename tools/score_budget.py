"""Check each path against the corpus, then score deadlines separately from optimal lengths."""
from pathlib import Path
from score_long_hard import repo,replay
import csv,statistics,sys,math
from collections import Counter
fields="case budget mode cpu elapsed ref found length lower expanded rss_kib windows win first second path".split()
def check(ok,key):
    if not ok:raise ValueError(key)
def load(root,beam=False):
    boards={}
    for line in (repo/"benchmarks/deepcubea496.txt").read_text().splitlines():
        if line and not line.startswith('#'):
            i,d,*b=map(int,line.split());boards[i]=(d,b)
    out={};root=Path(root)
    for p in ([root] if root.is_file() else sorted(root.rglob('*.csv'))):
        with p.open() as f:
            for row in csv.reader(f):
                if row==fields:continue
                check(len(row)==len(fields),p)
                r=dict(zip(fields,row))
                for name in fields:
                    if name not in ('path','first','second','mode','elapsed'):r[name]=int(r[name])
                r['elapsed']=float(r['elapsed'])
                i,t,m=r['case'],r['budget'],r['mode'];key=(t,m,i)
                d,b=boards[i];u=r['length']
                check(key not in out and r['ref']==d and t in (5,30),key)
                check((t==5 and m in ('orig','cap8','cap16','quota')) if beam else m in (['rev8','warm'] if t==5 else ['rev8','warm','split14','split20']),key)
                check(0<r['elapsed']<t+10 and r['rss_kib']>0 and 0<=r['lower']<=d,key)
                for v in ('path','first','second'):
                    s=r[v]
                    if s:check(len(s)>=d and (len(s)-d)%2==0 and replay(b,s),(key,v))
                check(r['found']==int(bool(r['path'])) and u==len(r['path']),key)
                if m=='rev8':check(r['first']==r['path'] and not r['second'],key)
                if m=='warm':check(r['second']==r['path'] and not r['first'],key)
                seeds=[s for s in (r['first'],r['second']) if s]
                if beam:
                    check(r['first']==r['path'] and not r['second'] and r['windows']>=r['win']>=0,key)
                    r['passes']=r['windows'];r['improvements']=r['win'];r['windows']=r['win']=0
                elif r['win']:
                    check(m.startswith('split') and r['windows']>0 and u>0 and u<=min(map(len,seeds))-2,key)
                elif seeds:check(r['path'] in seeds and u==min(map(len,seeds)),key)
                out[key]=r
    return out
def summarize(data):
    for t,m in sorted(set(k[:2] for k in data)):
        rr=[r for (s,n,i),r in data.items() if (t,m)==(s,n)]
        solved=[r for r in rr if r['found']]
        ex=[r['length']-r['ref'] for r in solved]
        err=[100*(r['length']/r['ref']-1) for r in solved]
        times=sorted(r['elapsed'] for r in rr)
        print(t,m,len(rr),'solved',len(solved),'exact',ex.count(0),'cert',sum(r['length']==r['lower'] for r in solved),'hist',dict(sorted(Counter(ex).items())))
        print('mean length, extra, pct, max pct',statistics.mean(r['length'] for r in solved),statistics.mean(ex),statistics.mean(err),max(err))
        print('mean p95 max sec over RSS MiB',statistics.mean(times),times[math.ceil(.95*len(rr))-1],max(times),sum(x>t for x in times),max(r['rss_kib'] for r in rr)/1024)
        print('bridges',sum(r['windows']>0 for r in rr),'wins',[r['case'] for r in rr if r['win']],'distinct ties',sum(r['first']!=r['second'] and len(r['first'])==len(r['second']) for r in rr))
def complete(data):
    expected={(t,m,i) for t in (5,30) for m in (['rev8','warm'] if t==5 else ['rev8','warm','split14','split20']) for i in range(1,497)}
    check(set(data)==expected,'missing or extra rows')
    for i in range(1,497):
        for t,count in [(5,2),(30,4)]:
            check(len({r['cpu'] for (s,m,j),r in data.items() if i==j and t==s})==count,(i,t))
if __name__=='__main__':
    data=load(sys.argv[1],'--beam' in sys.argv)
    if '--beam' in sys.argv:
        check(len(data)==1984 and all(len({data[5,m,i]['cpu'] for m in ['orig','cap8','cap16','quota']})==4 for i in range(1,497)),'incomplete beam runs')
    elif '--partial' not in sys.argv:complete(data)
    summarize(data)
