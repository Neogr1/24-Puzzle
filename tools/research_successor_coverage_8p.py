import collections, random, time, json, argparse
GOAL=tuple(range(1,9))+(0,)
ADJ=[tuple(j for j in range(9) if abs(i//3-j//3)+abs(i%3-j%3)==1) for i in range(9)]

def moves(s):
    z=s.index(0)
    for j in ADJ[z]:
        t=list(s);t[z],t[j]=t[j],t[z];yield tuple(t)

def exact():
    d={GOAL:0};q=collections.deque([GOAL])
    while q:
        s=q.popleft()
        for t in moves(s):
            if t not in d:d[t]=d[s]+1;q.append(t)
    return d

def pdb(group):
    start=tuple(GOAL.index(t) for t in (0,)+group);d={start:0};q=collections.deque([start])
    while q:
        s=q.popleft();v=d[s]
        for j in ADJ[s[0]]:
            t=list(s);t[0]=j;c=int(j in s[1:])
            if c:t[s.index(j)]=s[0]
            t=tuple(t)
            if v+c<d.get(t,999):
                d[t]=v+c;(q.append if c else q.appendleft)(t)
    return d

def mix(x):
    x=(x^(x>>16))*0x45d9f3b & 0xffffffff;x=(x^(x>>16))*0x45d9f3b & 0xffffffff;return x^(x>>16)

def run(start,width,mode,H,G,salt,cap=50):
    layer={start:-1};expanded=0;swaps=0
    for depth in range(cap+1):
        if 0 in layer:return depth,expanded,swaps
        nxt={}
        for x,p in layer.items():
            expanded+=1
            for y in G[x]:
                if y!=p and y not in nxt:nxt[y]=x
        if not nxt:break
        ranked=sorted(nxt,key=lambda x:(H[x],mix(x^salt),x))
        keep=ranked[:width]
        if mode!='base' and len(ranked)>width:
            h=H[keep[-1]];lo=width-1
            while lo and H[ranked[lo-1]]==h:lo-=1
            hi=width
            while hi<len(ranked) and H[ranked[hi]]==h:hi+=1
            if hi>width:
                fixed=ranked[:lo];band=ranked[lo:hi];slots=width-lo
                kids={x:tuple(y for y in G[x] if y!=nxt[x]) for x in band}
                if mode=='look':
                    selected=sorted(band,key=lambda x:(min((H[y] for y in kids[x]),default=999),-sum(H[y]==H[x]-1 for y in kids[x]),mix(x^salt),x))[:slots]
                else:
                    # Cover distinct descendants in the best child-h bucket.
                    covered={y for x in fixed for y in G[x] if y!=nxt[x] and H[y]<=h-1}
                    best={x:tuple(y for y in kids[x] if H[y]==min((H[t] for t in kids[x]),default=999)) for x in band}
                    selected=[];remaining=set(band)
                    for _ in range(slots):
                        x=min(remaining,key=lambda x:(min((H[y] for y in kids[x]),default=999),-sum(y not in covered for y in best[x]),-len(best[x]),mix(x^salt),x))
                        selected.append(x);remaining.remove(x);covered.update(best[x])
                swaps+=len(set(selected)-set(keep[lo:]));keep=fixed+selected
        layer={x:nxt[x] for x in keep}
    return cap+2,expanded,swaps

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--count',type=int,default=500);ap.add_argument('--seed',type=int,default=20261216);args=ap.parse_args();t=time.perf_counter()
    d=exact();states=list(d);idx={s:i for i,s in enumerate(states)};groups=((1,2,3,4),(5,6,7,8));p=[pdb(g) for g in groups];H=[];G=[]
    for s in states:
        pos=[s.index(i) for i in range(9)];H.append(sum(a[tuple(pos[i] for i in (0,)+g)] for a,g in zip(p,groups)));G.append(tuple(idx[y] for y in moves(s)))
    assert len(states)==181440 and all(h<=d[s] for h,s in zip(H,states));assert all(abs(H[x]-H[y])<=1 for x in range(len(G)) for y in G[x]);rng=random.Random(args.seed);sample=rng.sample([i for i,s in enumerate(states) if d[s]>=20],args.count)
    print('oracle',len(states),'pdb',[len(a) for a in p],'sample',args.count,'seed',args.seed,flush=True)
    for width in (4,8,16):
        out={m:[] for m in ('base','look','coverage')}
        for i in sample:
            salt=mix(i^args.seed)
            for m in out:out[m].append(run(i,width,m,H,G,salt))
        base=out['base'];opt=[d[states[i]] for i in sample]
        for m,rows in out.items():
            lengths=[r[0] for r in rows];b=[r[0] for r in base];res={'width':width,'mode':m,'solved':sum(x<=50 for x in lengths),'exact':sum(x==y for x,y in zip(lengths,opt)),'capped_mean_extra':round(sum(x-y for x,y in zip(lengths,opt))/len(opt),4),'wtl':[sum(x<y for x,y in zip(lengths,b)),sum(x==y for x,y in zip(lengths,b)),sum(x>y for x,y in zip(lengths,b))],'expanded':sum(r[1] for r in rows),'swaps':sum(r[2] for r in rows)};print(json.dumps(res),flush=True)
    print('elapsed',round(time.perf_counter()-t,3))
if __name__=='__main__':main()
