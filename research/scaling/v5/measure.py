from evaluate import *
import statistics as st,random,math
def compare(a,b,label):
    delta=[a[i]-b[i]for i in a]
    rng=random.Random(943)
    means=sorted(sum(rng.choices(delta,k=len(delta)))/len(delta)for _ in range(10000))
    win=sum(d>0 for d in delta);loss=sum(d<0 for d in delta);n=win+loss
    p=min(1,2*sum(math.comb(n,i)for i in range(min(win,loss)+1))/2**n)
    ordered=sorted(-x for x in delta)
    print(label,'n',len(a),'means %.3f %.3f change %+.3f%%'%(st.mean(a.values()),st.mean(b.values()),100*(sum(b.values())/sum(a.values())-1)), 'W/T/L',win,delta.count(0),loss,'saved CI',round(means[249],3),round(means[9749],3),'sign p %.4g'%p,'excess median/p90/max',st.median(ordered),ordered[math.ceil(len(a)*.9)-1],max(ordered))
def analysis(folder,offset):
    results={}
    for w in [6,7]:
        rows=fresh(w,42,offset)
        refs={i:d for i,d,b in rows}
        boards,g=audit(folder,w)
        assert boards=={i:b for i,d,b in rows}
        a={'public':refs}
        for label,r in g.items():
            assert set(r)==set(refs)
            assert all(float(x['seconds'])<=5 and int(x['length'])>=0 for x in r.values())
            a[label]={i:int(x['length'])for i,x in r.items()}
            compare(refs,a[label],label+' vs public')
        if 'm1' in a:compare(a['m1'],a['s1'],'solver vs v4')
        with open(f'{folder}/compare{w}.csv','w')as f:
            print('index',*a.keys(),sep=',',file=f)
            for i in refs:print(i,*(x[i]for x in a.values()),sep=',',file=f)
        results[w]=a
    return results
if __name__=='__main__':
    x=analysis('test',4)
    if sys.argv[1]=='all':
        y=analysis('confirm',5)
        for w in [6,7]:
            compare(x[w]['public']|y[w]['public'],x[w]['s1']|y[w]['s1'],str(w)+' combined')
