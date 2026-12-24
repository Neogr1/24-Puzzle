from test import sample,st,audit,csv,Path,sys
import random,math
def compare(ref,values,label):
    pairs=[(ref[i],v)for i,v in values.items()if i in ref]
    diff=[a-b for a,b in pairs];rng=random.Random(871)
    wins=sum(d>0 for d in diff);losses=sum(d<0 for d in diff);n=wins+losses
    boots=sorted(st.mean(rng.choices(diff,k=len(diff)))for _ in range(10000))
    p=min(1,2*sum(math.comb(n,i)for i in range(min(wins,losses)+1))/2**n)
    print(label,len(diff), 'W/T/L',wins,diff.count(0),losses,'saved %.3f, change %+.3f%%, CI [%.3f,%.3f], sign p %.5g'%(st.mean(diff),-100*sum(diff)/sum(a for a,b in pairs),boots[249],boots[9749],p))
