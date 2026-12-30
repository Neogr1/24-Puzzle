"""Learn small complementary portfolios from the fixed-bound recovery matrix."""
from data24 import R,develop,route,sys,random
from measure import fixed,read
pool=(R/'pool.cfg').read_text().splitlines()
n=len(pool)
def shared(d):
    ids=sorted(d);random.Random(2219287).shuffle(ids)
    limits={k:d[k][1]+2 for k in ids[:16]}
    tags=['separate1','reused1','reused2','separate2']
    aa=[fixed(tag,d,limits,7) for tag in tags]
    for key in aa[0]:assert len({a[key]['path']for a in aa})==1
    print('identical',len(aa[0]),'nonempty',sum(bool(r['path'])for r in aa[0].values()))
    for t,a in zip(tags,aa):
        print(t,'nodes',sum(int(r['expanded'])for r in a.values()),'seconds %.6f'%sum(float(r['seconds'])for r in a.values()))
    for i,j in [(0,1),(3,2)]:
        delta=[sum(float(aa[i][k,h]['seconds'])-float(aa[j][k,h]['seconds']) for h in range(7))for k in limits]
        print('faster',sum(x>0 for x in delta),'saved seconds %.6f'%sum(delta))
def fit(keys,live,a):
    # Approximate the execution cost by the total expanded nodes in the fixed training order.
    cost=[max(1,sum(int(a[k,j]['expanded'])for k in keys))for j in range(n)]
    masks=[sum(1<<i for i,k in enumerate(live)if a[k,j]['path'])for j in range(n)]
    dp={0:(0,())}
    for j,m in enumerate(masks):
        if m:
            for v,(c,seq) in list(dp.items()):
                z=v|m
                val=c+cost[j],seq+(j,)
                if z not in dp or val<dp[z]:dp[z]=val
    target=max(dp,key=int.bit_count)
    chosen=set(dp[target][1]);order=[];done=0
    while chosen:
        j=max(chosen,key=lambda j:((masks[j]&~done).bit_count()/cost[j],-j))
        order.append(j);chosen.remove(j);done|=masks[j]
    return order,[k for i,k in enumerate(live) if not done>>i&1]
def dedup(ids):return list(dict.fromkeys(ids))
def render(paths):
    lines=[]
    for j,seq in enumerate(paths):
        lines.append('-20 %d 0 0 0 0 0'%j)
        lines.extend(pool[m] for m in seq)
    return '\n'.join(lines)+'\n'
def train():
    d,old,_=develop()
    shared(d)
    a=fixed('gridres',d,{k:x+2 for k,(_,x,_)in d.items()},n)
    for j in range(n):
        print('option',j,'hits',sum(bool(a[k,j]['path'])for k in d),'expansions',sum(int(a[k,j]['expanded'])for k in d))
    live=sorted(k for k in d if int(old[k]['opening'])>d[k][1])
    print('opening misses',len(live))
    default=[0,1,2,3,4,5,6,7,8]
    reserve=[0,1,2,9,10,11,3,4,5,6,7,8,12,13,14,15]
    menus=[]
    for j in range(6):
        keys=sorted(k for k in d if route(old[k])==j)
        sub=[k for k in keys if k in live]
        path,miss=fit(keys,sub,a)
        print('class',j,'size',len(keys),'target',len(sub),'chosen',path,'uncovered',miss)
        for k in miss:print('miss',k,old[k]['opening'],d[k][1])
        menus.append(dedup(path+reserve))
    # Cross-validation keeps threshold choices and the pass pool fixed.
    for cap in [2500000,4000000,6000000]:
        count=[0]*3
        for k in live:
            keys=[i for i in d if i!=k and route(old[i])==route(old[k])]
            path,_=fit(keys,[i for i in live if i in keys],a)
            for j,seq in enumerate([default,dedup(path+reserve),menus[route(old[k])]]):
                nodes=0
                for m in seq:
                    nodes+=int(a[k,m]['expanded'])
                    if nodes>cap:break
                    if a[k,m]['path']:
                        count[j]+=1;break
        print('fixed-cost proxy',cap,'original/leave-one-out/fitted',*count)
    out=render(menus)
    if 'saved' in sys.argv:assert out==(R/'learned.cfg').read_text()
    else:open('learned.cfg','w').write(out)
    return menus
if __name__=='__main__':
    if 'share' in sys.argv:shared(develop()[0])
    else:train()
