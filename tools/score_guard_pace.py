"""Verify the follow-up study. The common loader uses 'quick' internally for unknown refs."""
from score_pace import load,repo,fields,wtl,check
import random,sys,csv,statistics as st
from collections import Counter,defaultdict
from pathlib import Path
def verify_sample():
    folder=repo/'benchmarks/uniform'
    def read(name):return [x for x in (folder/(name+'.txt')).read_text().splitlines() if x and x[0]!='#']
    skip={int(x.split()[0]) for x in read('quick496')}
    available=[x for x in read('uniform4096') if int(x.split()[0])<=2048 and int(x.split()[0]) not in skip]
    check(random.Random(20261227).sample(available,496)==read('reserve496'),'sample')
def score(src,dest):
    verify_sample()
    rows,order=load(src,validation=True)
    modes=('orig','fit','guard','keep')
    dest.mkdir(parents=True,exist_ok=True)
    rng=random.Random(20261221)
    for g,ids in order.items():
        label='reserve' if g=='quick' else 'public'
        print(label)
        with (dest/f'guard-{label}-summary.csv').open('w') as f:
            w=csv.writer(f,lineterminator='\n');w.writerow(['case','ref',*modes])
            for i in ids:w.writerow([i,rows[g,i,0,'orig']['ref'],*[rows[g,i,0,m]['n'] for m in modes]])
        for m in modes:
            rr=[rows[g,i,0,m] for i in ids]
            with (dest/f'pace-{label}-{m}.csv').open('w') as f:
                w=csv.DictWriter(f,fields,extrasaction='ignore',lineterminator='\n');w.writeheader();w.writerows(rr)
            ts=[float(a['elapsed']) for a in rr]
            print(m,'mean length',st.mean(a['n'] for a in rr),'seconds mean max late',round(st.mean(ts),4),max(ts),sum(t>5 for t in ts))
            if g=='public':print('error %',100*st.mean(a['n']/int(a['ref'])-1 for a in rr),Counter(a['n']-int(a['ref']) for a in rr))
            print('width',Counter(a['stages'][3][0] for a in rr if 3 in a['stages']),'reached deadline',sum(a['stages'][3][2]>=4.7 for a in rr if 3 in a['stages']))
            for old in modes[:modes.index(m)]:
                d=[rows[g,i,0,old]['n']-rows[g,i,0,m]['n'] for i in ids]
                samples=sorted(sum(rng.choices(d,k=len(ids)))/len(ids) for _ in range(10000))
                print('vs',old,wtl(d),'95%',round(samples[249],5),round(samples[9749],5),'extremes',min(d),max(d))
            for a in rr:
                seq=a['stages']
                if 3 not in seq or m not in ('guard','keep'):continue
                unit=seq[2][2]-seq[2][1];time=4.7-seq[3][1]
                if abs(unit*4-time)>.0001:check((seq[3][0]<32768)==(unit*4>time),a['case'])
if __name__=='__main__':score(Path(sys.argv[1]),Path(sys.argv[2]))
