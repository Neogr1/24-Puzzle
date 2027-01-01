"""Direct timing of both schedules on both engines. The joint candidate remains primary."""
from study import *
def factorial():
    mode=int((R/'selected.cfg' if 'saved' in sys.argv else Path('selected.cfg')).read_text().split()[1])
    d,g=fresh()
    arms=['old','faster','order','new']
    allrows={}
    for tag in arms:
        kernel=mode if tag in ('faster','new') else 0
        a=dataset(tag+'A',d,g['A'],kernel,0)|dataset(tag+'B',d,g['B'],kernel,0)
        allrows[tag]=a
        stats(tag,a)
    dev=sorted(k for k in d if k<600000)
    pub=public_ids(d,dev)
    test=sorted(set(d)-set(dev))
    def hits(rows,ids):return sum(len(rows[k]['path'])<=d[k][1]for k in ids)
    for tag in arms:
        a=allrows[tag]
        print('summary',tag,'development/optimal',hits(a,dev),hits(a,pub),'lengths',*[sum(len(a[k]['path'])for k in ids)for ids in [dev,test]])
        print('fresh best among four',tag,sum(len(a[k]['path'])==min(len(z[k]['path'])for z in allrows.values())for k in test))
    for u,v in [('old','faster'),('order','new'),('old','order'),('faster','new'),('old','new')]:
        a,b=allrows[u],allrows[v]
        print(u,'to',v)
        for t,ids in [('dev',dev),('public',pub),('fresh',test)]:compare(t,ids,a,b)
        if (u,v) in [('old','faster'),('order','new')]:
            prefix=[k for k in sorted(d)if all(a[k][j]==b[k][j]for j in ('open_nodes','opening','seed','four'))]
            speed('common opening',*[[float(m[k]['open_s'])for k in prefix]for m in (a,b)])
            for name,ids in [('A',g['A']),('B',g['B']),('both',sorted(d))]:
                e,f=[sum(int(m[k]['expanded'])for k in ids)for m in (a,b)]
                print('expanded',name,e,f,'change %.3f'%(100*(f/e-1)))
    for k in test:
        lengths=[len(allrows[tag][k]['path'])for tag in arms]
        if len(set(lengths))>1:print('fresh disagreement',k,d[k][2],*lengths)
if __name__=='__main__':factorial()
