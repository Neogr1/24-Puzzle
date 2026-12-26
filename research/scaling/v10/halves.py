from check import *
# Pair archived 2.35 s development runs without using public lengths in the decision.
def get(name,arm):
    return {int(x['case']):x for x in csv.DictReader(open(name+'.csv'))if int(x['model'])==arm}
b,d=source(7,'dev2')
x=get('scout',0)
def pair(k):
    y=get('scout',k)
    assert x.keys()==y.keys()==b.keys()
    assert max(float(x[i]['seconds'])+float(y[i]['seconds'])for i in b)<5
    return {i:min(int(x[i]['length']),int(y[i]['length']))for i in b}
if __name__=='__main__':
    full={i:int(r['length'])for i,r in get('restart',0).items()}
    for k in (3,7,16,22,23,35,38):report(full,pair(k),'v9 plus '+str(k))
