from stats import *
for w in (6,7):
    boards,g=audit('test',w)
    assert len(boards)==32 and len(g)==3
    for group in g.values():
        assert set(group)==set(boards)
        assert all(float(r['seconds'])<=5 for r in group.values())
    for m in ('b2' if w==6 else 'b4','a0'):
        pairs=[(int(g[m][i]['length']),int(g['c1'][i]['length']))for i in boards]
        pairs=[(a,b)for a,b in pairs if min(a,b)>=0]
        delta=[a-b for a,b in pairs];rng=random.Random(7741)
        vals=sorted(st.mean(rng.choices(delta,k=len(delta))) for _ in range(10000))
        wins=sum(d>0 for d in delta);loss=sum(d<0 for d in delta)
        p=min(1,2*sum(math.comb(wins+loss,i)for i in range(min(wins,loss)+1))/2**(wins+loss))
        print(m,'paired mean',st.mean(a for a,b in pairs),st.mean(b for a,b in pairs),'W/T/L',wins,delta.count(0),loss,'saved',st.mean(delta),'relative%',100*sum(delta)/sum(a for a,b in pairs),'bootstrap95',vals[249],vals[9749],'sign p',p)
