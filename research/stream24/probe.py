"""Report resource and length changes using paired raw records. No new search."""
from study import *
def inspect():
    d,ids,pilot,dev,legacy=cases()
    def fetch(tag,keys):return {int(r['id']):r for r in csv.DictReader(((R if 'saved' in sys.argv else Path('.'))/(tag+'.csv')).open())if int(r['id'])in keys}
    old,new=[fetch(tag,ids) for tag in ('classic','guard')]
    for k in [20174,351,704017,701030,703009]:
        print('old case',k,'chosen',old[k]['curve'],'guarded',new[k]['curve'])
    for which in ('classic','guard','mixed'):
        a=fetch(which,ids)
        print('curve',which,'hits at 2.5M to 6M')
        for cap in range(2500000,6000001,500000):
            reachable=[k for k in ids if length(a[k],cap)<=d[k][1]]
            print(cap,len(reachable),sum(k in legacy for k in reachable),sum(k in public_ids(d,dev) for k in reachable))
    d,g=fresh()
    test=[k for k in d if k>=800000]
    a,b=[fetch(t+'A',d)|fetch(t+'B',d) for t in ['old','new']]
    for name,keys in [('A',g['A']),('B',g['B']),('dev',dev),('fresh',test),('combined',sorted(d))]:
        base=[int(a[k]['expanded'])for k in keys]
        new=[int(b[k]['expanded'])for k in keys]
        print('nodes',name,sum(base),sum(new),'gain %.3f'%(100*(sum(new)/sum(base)-1)))
        speed('opening '+name,*[[float(r[k]['open_s'])for k in keys]for r in [a,b]])
        print('identical opening',name,sum(all(a[k][f]==b[k][f]for f in ['seed','four','opening','open_nodes'])for k in keys))
    for key in ('old','new'):
        z=a if key=='old' else b
        ids=[k for k in test if len(z[k]['path'])==int(z[k]['lower'])]
        print('lower bound matches',key,len(ids))
if __name__=='__main__':inspect()
