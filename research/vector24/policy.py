from prep import *
from itertools import combinations
def features(r):
    lower,seed,four,opening=map(int,[r[k] for k in ('lower','seed','four','opening')])
    return [four,seed-four,opening-lower,seed-opening,four-opening,opening,-1,lower,four if seed==four else -1]
def learn(label,route,verbose=True):
    d=dev()
    # Only decisions with work left; labels mean at least one witness at or below reference.
    active={int(r['id']):features(r)for r in label if int(r['opening'])>d[int(r['id'])][1]}
    assert len(label)==len(d) and len(route)==len(d)*12
    ids=sorted(active)
    full=(1<<len(ids))-1
    hit=[0]*12
    for r in route:
        i=int(r['id']);j=int(r['arm'])
        if i in active and r['path']:hit[j]|=1<<ids.index(i)
    # Candidate split thresholds are independent of the target values.
    splits=[]
    for feature,grid in enumerate([range(100,117,2),[1,3,5],range(18,29,2),[1,3,5],[1,3],range(100,117,2),[],range(78,99,2),[0,100,106,110]]):
        for limit in grid:
            above=sum(1<<j for j,i in enumerate(ids)if active[i][feature]>=limit)
            splits.append((feature,limit,above,full^above))
    size=int.bit_count
    for budget in (1,2,3):
        families=[]
        for sel in combinations(range(12),budget):
            bits=0
            for j in sel:bits|=hit[j]
            families.append((sel,bits))
        def best(keep):
            return max(families,key=lambda a:size(keep&a[1]))
        def train(keep):
            const=best(keep)
            score=size(keep&const[1])
            model=('fixed',const[0]);predict=const[1]
            for feat,lim,a,b in splits:
                if min(size(keep&a),size(keep&b))<8:continue
                high=best(keep&a);low=best(keep&b)
                union=(a&high[1])|(b&low[1])
                if size(keep&union)>score:
                    score=size(keep&union);model=(feat,lim,high[0],low[0]);predict=union
            return model,predict
        outcome=[]
        for j in range(len(ids)):
            part=1<<j;keep=full^part
            outcome.append((int(bool(best(keep)[1]&part)),int(bool(train(keep)[1]&part))))
        c=best(full)
        model,y=train(full)
        if verbose:print('active',len(ids),'budget',budget,'fixed',c[0],size(c[1]),'split',model,size(y),'LOO fixed vs split',sum(x for x,y in outcome),sum(y for x,y in outcome))
if __name__=='__main__':
    from analyze import read
    learn(read('labels'),read('route'))
