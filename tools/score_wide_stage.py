"""Reuse reference and replay checks from score_route for uninterrupted passes."""
import score_route as route
from score_route import repo,check,Path,fields
from collections import Counter
import csv,sys,random,statistics as st
def analyze(src,dest):
    modes=['orig','complete','skip2','skip8']
    route.test=modes
    b,rows=route.load(src,repo/'benchmarks',True)
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'wide-stage-raw.csv').open('w') as f,(dest/'wide-stage-summary.csv').open('w') as sf:
        w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
        sw=csv.writer(sf,lineterminator='\n');sw.writerow(['case','ref',*modes,'forward'])
        for i in b:
            r=[rows[i,m] for m in modes]
            for a in r:
                check(int(a['chosen'])==int(a['mode']=='complete' and int(a['last'])==0 and int(a['gap'])>20),i)
            w.writerows(r);sw.writerow([i,b[i][0],*[a['length'] for a in r],r[1]['chosen']])
    rng=random.Random(20261220)
    for m in modes:
        rr=[rows[i,m] for i in b]
        t=sorted(float(a['seconds']) for a in rr)
        lens=[len(a['path']) for a in rr]
        d=[v-b[i][0] for i,v in zip(b,lens)]
        diff=[len(rows[i,'orig']['path'])-len(rows[i,m]['path']) for i in b]
        samples=sorted(sum(rng.choices(diff,k=len(b)))/len(b) for _ in range(10000))
        print(m,'mean',st.mean(lens),'mean extra',st.mean(d),'error %',100*st.mean(v/b[i][0] for i,v in zip(b,d)),Counter(d))
        print('seconds mean p95 max late',st.mean(t),t[471],t[-1],sum(v>5 for v in t),'switches',sum(int(a['chosen']) for a in rr))
        print('W/T/L/net',sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),sum(diff),'CI',samples[249],samples[9749])
    for act in ['0','1']:
        ids=[i for i in b if rows[i,'complete']['chosen']==act]
        print('complete',act,len(ids),'net',sum(len(rows[i,'orig']['path'])-len(rows[i,'complete']['path']) for i in ids))
if __name__=='__main__':analyze(Path(sys.argv[1]),Path(sys.argv[2]))
