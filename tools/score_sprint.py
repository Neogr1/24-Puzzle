"""Audit five-second public496 search and compare paired lengths."""
from score_corner import check,replay,repo
from pathlib import Path
import sys,csv,random,statistics as st
from collections import Counter
modes=['orig','forward','reverse','split']
fields='case budget mode cpu seconds reference found length lower expanded rss_kib passes improvements beam reverse_end path'.split()
def run(src,dest):
    b={}
    for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if not line.strip() or line.startswith('#'):continue
        i,d,*board=map(int,line.split());b[i]=d,board
    check(len(b)==496,'corpus')
    rows={}
    for f in ([src] if src.is_file() else src.rglob('5_*.csv')):
        for r in csv.reader(f.open()):
            if r==fields:continue
            check(len(r)==len(fields),f)
            a=dict(zip(fields,r));i=int(a['case']);m=a['mode'];k=i,m
            check(k not in rows and m in modes and a['budget']=='5',k)
            ref,board=b[i];n=int(a['length'])
            check(int(a['reference'])==ref and int(a['lower'])<=ref<=n and (n-ref)%2==0,k)
            check(a['found']=='1' and n==len(a['path']) and replay(board,a['path']),k)
            if a['beam']:check(replay(board,a['beam']) and len(a['beam'])>=n,k)
            check(0<float(a['seconds'])<7,k)
            rows[k]=a
    check(len(rows)==1984,'incomplete')
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'sprint-raw.csv').open('w') as f,(dest/'sprint-summary.csv').open('w') as g:
        w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
        sw=csv.writer(g,lineterminator='\n');sw.writerow(['case','ref',*modes])
        for i in b:
            r=[rows[i,m] for m in modes]
            check(len({a['cpu'] for a in r})==4,i)
            w.writerows(r);sw.writerow([i,b[i][0],*[a['length'] for a in r]])
    rng=random.Random(20261220)
    for m in modes:
        rr=[rows[i,m] for i in b]
        times=sorted(float(a['seconds']) for a in rr)
        lens=[len(a['path']) for a in rr];d=[n-b[i][0] for i,n in zip(b,lens)]
        print(m,'mean length, extra, % error',st.mean(lens),st.mean(d),100*st.mean(x/b[i][0] for i,x in zip(b,d)),Counter(d))
        print('mean p95 max late',st.mean(times),times[471],max(times),sum(t>5 for t in times),'proved',sum(a['lower']==a['reference'] for a in rr),'reverse',sum(float(a['reverse_end'])>0 for a in rr),'beam improved',sum(len(a['beam'])>len(a['path']) for a in rr))
        if m=='orig':continue
        diff=[len(rows[i,'orig']['path'])-len(rows[i,m]['path']) for i in b]
        samples=sorted(sum(rng.choices(diff,k=len(b)))/len(b) for _ in range(10000))
        print('vs orig W/T/L/net',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),sum(diff),'95%',samples[249],samples[9749])
    print('best available across four (diagnostic)',Counter(min(len(rows[i,m]['path']) for m in modes)-b[i][0] for i in b))
    for m in modes[1:]:
        for flag in ([True,False] if m!='forward' else [False]):
            group=[i for i in b if (float(rows[i,m]['reverse_end'])>0)==flag]
            d=[len(rows[i,'orig']['path'])-len(rows[i,m]['path']) for i in group]
            print(m,flag,len(d),sum(x>0 for x in d),sum(x<0 for x in d),sum(d))
    best=[min(len(rows[i,m]['path']) for m in modes) for i in b]
    print('oracle',st.mean(best),st.mean(100*(n-ref)/ref for n,(ref,_) in zip(best,b.values())))
    print('same beam path',sum(len({rows[i,m]['beam'] for m in modes[1:]})==1 for i in b))
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else Path('sprint-output'))
