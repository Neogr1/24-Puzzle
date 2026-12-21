"""Break down Live20 vs Warm2 by initial Manhattan distance, including paired uncertainty."""
from score_warm_live import load,wtl
import random,sys,statistics as st
from pathlib import Path
from collections import defaultdict
def md(b):
    return sum(abs(t//5-i//5)+abs(t%5-i%5) for i,t in enumerate(b) if t!=24)
def interval(d,seed=20261230):
    r=random.Random(seed)
    y=sorted(st.mean(r.choices(d,k=len(d))) for _ in range(10000))
    return round(y[249],5),round(y[9749],5)
def main(src):
    rows,boards=load(src)
    for g in ('public','random'):
        ids=[i for group,i in boards if group==g]
        x={i:md(boards[g,i][2]) for i in ids}
        def length(i,m):return rows[g,i,m]['n']
        d={i:length(i,'warm')-length(i,'live20') for i in ids}
        print(g,'MD',st.mean(x.values()),'max gain/loss',max(d.values()),min(d.values()),'best of two (diagnostic only)',st.mean(min(length(i,'warm'),length(i,'live20')) for i in ids))
        for a,b in [(0,60),(60,70),(70,80),(80,200),(0,200)]:
            s=[i for i in ids if a<=x[i]<b]
            if not s:continue
            print('MD',a,b,len(s),wtl([d[i] for i in s]),'means',*[round(st.mean(length(i,m) for i in s),4) for m in ('warm','live20')])
        for m in ('orig','warm','live24','live20'):
            times=[float(rows[g,i,m]['elapsed']) for i in ids]
            print(m,'median time',st.median(times),'95th time',sorted(times)[471],'over',sum(t>5 for t in times))
        def cluster(values):
            batches=defaultdict(list)
            for i,v in zip(ids,values):batches[rows[g,i,'warm']['shard']].append(v)
            print('shards',wtl([sum(z) for z in batches.values()]),'cluster interval',interval([sum(z)/len(z) for z in batches.values()]))
        cluster(list(d.values()))
        cluster([length(i,'orig')-length(i,'live20') for i in ids])
        if g=='public':
            matches=[int(length(i,'live20')==boards[g,i][1])-int(length(i,'warm')==boards[g,i][1]) for i in ids]
            print('exact delta',wtl(matches));cluster(matches)
        if g=='random':
            print('hard253 subset',wtl([d[i] for i in ids if i in hard]))
        print('largest differences',[(i,x[i],length(i,'warm'),length(i,'live20')) for i in sorted(ids,key=lambda i:d[i])[:4]+sorted(ids,key=lambda i:d[i])[-4:]])
if __name__=='__main__':
    from score_warm_live import sample
    hard=sample('hard253')
    main(Path(sys.argv[1]))
