"""Replay the end-of-beam and final paths and compare both lengths."""
from score_live_width import fields,modes,wtl,check,repo,replay,readlines
import csv,sys,random,statistics as st
from pathlib import Path
def run(src,dest):
    names=fields+['seed','beam_sec']
    cases=random.Random(20261229).sample(readlines('uniform/hard253'),128)
    boards={int(l.split()[0]):list(map(int,l.split()[2:])) for l in cases}
    ids=list(boards)
    limits={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'docs/research/segment-records.csv').open())}
    rows={}
    for f in ([src] if src.is_file() else sorted(src.rglob('pace-*.csv'))):
        for raw in csv.reader(f.open()):
            if raw==names:continue
            check(len(raw)==len(names),f)
            a=dict(zip(names,raw));i,m=int(a['case']),a['mode'];k=i,m
            check(k not in rows and m in modes and ids.index(i)%16==int(a['shard']) and a['ref']=='-1',k)
            check(all(replay(boards[i],a[x]) for x in ('seed','path')),k)
            lo,hi=limits[i];n=len(a['path']);u=len(a['seed'])
            check(max(lo,int(a['lower']))<=min(hi,n) and n<=u and (u-n)%2==0,k)
            check(0<float(a['beam_sec'])<=float(a['elapsed'])<31,k)
            passes=[x.split(':') for x in a['trace'].strip(';').split(';')]
            check(int(passes[-1][-1])==u and sum(int(x[4]) for x in passes)==int(a['expanded']),k)
            check(float(passes[-1][3])<=float(a['beam_sec'])+.00001,k)
            a['changed']=bool(a['changes']) or (len(passes)>3 and int(passes[3][1])<32768)
            rows[k]=a
    check(len(rows)==512,'rows')
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'carry-raw.csv').open('w') as f,(dest/'carry-summary.csv').open('w') as sf:
        w=csv.DictWriter(f,names,extrasaction='ignore',lineterminator='\n');w.writeheader()
        sw=csv.writer(sf,lineterminator='\n')
        sw.writerow(['case',*[m+'_'+x for x in ('seed','path') for m in modes]])
        for i in ids:
            r=[rows[i,m] for m in modes]
            check(len({a['cpu'] for a in r})==4 and max(int(a['lower']) for a in r)<=min(len(a['path']) for a in r),i)
            w.writerows(r);sw.writerow([i,*[len(a[x]) for x in ('seed','path') for a in r]])
    rng=random.Random(20261229)
    for m in modes:
        rr=[rows[i,m] for i in ids]
        print(m,'times',*[max(float(a[x]) for a in rr) for x in ('beam_sec','elapsed')],'changed',sum(a['changed'] for a in rr),'improved',sum(len(a['path'])<len(a['seed']) for a in rr))
        for x in ('seed','path'):
            print(x,st.mean(len(a[x]) for a in rr))
            for old in modes[:modes.index(m)]:
                d=[len(rows[i,old][x])-len(rows[i,m][x]) for i in ids]
                samples=sorted(sum(rng.choices(d,k=len(d)))/len(d) for _ in range(10000))
                print(old,wtl(d),samples[249],samples[9749])
        for old in ['orig','keep']:
            if old==m:continue
            for sign in [1,0,-1]:
                group=[i for i in ids if (lambda v:(v>0)-(v<0))(len(rows[i,old]['seed'])-len(rows[i,m]['seed']))==sign]
                print('initial vs',old,sign,len(group),wtl([len(rows[i,old]['path'])-len(rows[i,m]['path']) for i in group]))
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]))
