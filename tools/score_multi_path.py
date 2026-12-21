"""Independently check the shared seed, eligible corner and each candidate."""
from score_live_width import fields,wtl,check,repo,replay,readlines
import csv,sys,random,statistics as st
from collections import Counter
from pathlib import Path
modes=('last','early','split','extra')
history=('p512','p2048','p8192')
def corner(board,path):
    b=list(board);z=b.index(24)
    for j in range(min(len(path),12)+1):
        if z in (0,4,20,24):return tuple(b),j
        if j<len(path):
            q=z+dict(U=-5,D=5,L=-1,R=1)[path[j]]
            b[z],b[q]=b[q],b[z];z=q
    return None,0
def run(src,dest):
    names=fields+['seed','beam_sec',*history,'chosen','cand1','cand2','mid','reverse_end']
    pool=readlines('uniform/hard253')
    skip=set(random.Random(20261229).sample(pool,128))
    cases=random.Random(20261231).sample([x for x in pool if x not in skip],112)
    boards={int(l.split()[0]):list(map(int,l.split()[2:])) for l in cases}
    ids=list(boards)
    limits={int(a['id']):(int(a['lower']),int(a['upper'])) for a in csv.DictReader((repo/'docs/research/segment-records.csv').open())}
    rows={}
    for f in ([src] if src.is_file() else sorted(src.rglob('pace-*.csv'))):
        for raw in csv.reader(f.open()):
            if raw==names:continue
            check(len(raw)==len(names),f)
            a=dict(zip(names,raw));i,m=int(a['case']),a['mode'];k=i,m
            check(k not in rows and m in modes and ids.index(i)%16==int(a['shard']) and a['ref']=='-1' and a['rep']=='0',k)
            b=boards[i]
            check(all(replay(b,a[x]) for x in ('seed','path','mid')),k)
            check(all(not a[x] or replay(b,a[x]) for x in (*history,'cand1','cand2')),k)
            lo,hi=limits[i];n=len(a['path']);u=len(a['seed'])
            check(max(lo,int(a['lower']))<=min(hi,n) and n<=len(a['mid'])<=u and (u-n)%2==0,k)
            check(0<float(a['beam_sec'])<=float(a['reverse_end'])<=float(a['elapsed'])<31,k)
            passes=[x.split(':') for x in a['trace'].strip(';').split(';')]
            check(int(passes[-1][-1])==u and sum(int(x[4]) for x in passes)==int(a['expanded']),k)
            check(float(passes[-1][3])<=float(a['beam_sec'])+.00001,k)
            for j,x in enumerate(history):
                check(len(a[x])==(int(passes[j][-1]) if j<len(passes) else 0),k)
            cp,cut=corner(b,a['seed'])
            chosen=-1
            for j in (2,1,0):
                x=a[history[j]]
                if not x:continue
                ep,other=corner(b,x)
                if ep and ep!=cp:
                    chosen=j;break
            check(int(a['chosen'])==chosen,k)
            if a['cand1']:
                check(cp and (chosen<0 or m!='early') and a['cand1'].startswith(a['seed'][:cut]) and len(a['cand1'])<=u,k)
            if a['cand2']:
                check(chosen>=0 and m!='last' and a['cand2'].startswith(x[:other]) and len(a['cand2'])<=len(x),k)
            check(min((a[x] for x in ('seed','cand1','cand2') if a[x]),key=len)==a['mid'],k)
            a['cp']=bool(cp);rows[k]=a
    check(len(rows)==448,'rows')
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'multi-raw.csv').open('w') as f,(dest/'multi-summary.csv').open('w') as sf:
        w=csv.DictWriter(f,names,extrasaction='ignore',lineterminator='\n');w.writeheader()
        sw=csv.writer(sf,lineterminator='\n')
        sw.writerow(['case','seed','has_corner','chosen',*[m+'_'+x for x in ('mid','path') for m in modes]])
        for i in ids:
            r=[rows[i,m] for m in modes]
            check(len({a['cpu'] for a in r})==4 and max(int(a['lower']) for a in r)<=min(len(a['path']) for a in r),i)
            for x in ['trace','changes','seed','beam_sec','expanded',*history,'chosen']:
                check(len({a[x] for a in r})==1,(i,x))
            w.writerows(r);sw.writerow([i,len(r[0]['seed']),int(r[0]['cp']),r[0]['chosen'],*[len(a[x]) for x in ('mid','path') for a in r]])
    rng=random.Random(20261231)
    print('chosen',Counter((rows[i,'last']['chosen'],rows[i,'last']['cp']) for i in ids))
    for m in modes:
        rr=[rows[i,m] for i in ids]
        print(m,'times',*[max(float(a[x]) for a in rr) for x in ('beam_sec','elapsed')],'late',sum(float(a['elapsed'])>30 for a in rr),'seed/mid/final',*[st.mean(len(a[x]) for a in rr) for x in ('seed','mid','path')])
        print('alt attempts/wins',sum(bool(a['cand2']) for a in rr),sum(bool(a['cand2']) and len(a['cand2'])<min(len(a['seed']),len(a['cand1'] or a['seed'])) for a in rr))
        if m=='last':continue
        for x in ('mid','path'):
            for typ in ('all','changed','unchanged','missing','both'):
                def include(a):
                    if typ=='all':return True
                    if typ=='unchanged':return a['chosen']=='-1'
                    return a['chosen']!='-1' and (typ=='changed' or a['cp']==(typ=='both'))
                d=[len(rows[i,'last'][x])-len(rows[i,m][x]) for i in ids if include(rows[i,m])]
                if not d:continue
                samples=sorted(sum(rng.choices(d,k=len(d)))/len(d) for _ in range(10000))
                print(x,typ,wtl(d),round(samples[249],4),round(samples[9749],4))
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]))
