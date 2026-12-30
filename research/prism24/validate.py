from data24 import R,V,develop,sample,dump,load_known,random,route,sys
from measure import timed,stats,compare,fixed
def dev_eval(tag):
    d,old,_=develop()
    u=timed(tag,d,d)
    print('same opening class',sum(route(u[k])==route(old[k])for k in d))
    print(tag,'target hits',sum(len(u[k]['path'])<=d[k][1]for k in d))
    print(tag,'total',sum(len(u[k]['path'])for k in d),'public hits',sum(len(u[k]['path'])==d[k][1] for k in d if d[k][2]in('korf50','deepcubea496')))
    for k in sorted(d):
        r=u[k]
        if len(r['path'])>d[k][1]:
            print('miss',k,d[k][1],len(r['path']),route(r),r['lower'],r['opening'],r['track'] or 'none')
def pair(prep=False):
    d,g=sample()
    dev,_,_=develop()
    a,b=[timed(tag+'A',d,g['A'])|timed(tag+'B',d,g['B']) for tag in ['control','model']]
    ok=stats('control',a) and stats('model',b)
    assert all(a[k]['lower']==b[k]['lower'] for k in d)
    fresh=sorted(set(d)-set(dev))
    pub=sorted(k for k in dev if dev[k][2] in ('korf50','deepcubea496'))
    assert len(pub)==22
    def hits(ids,v):return sum(len(v[k]['path'])<=d[k][1] for k in ids)
    red=[]
    for name,ids in [('development',sorted(dev)),('optimal22',pub),('fresh',fresh)]+[(name,[k for k in d if d[k][2]==name])for name in sorted({v[2]for v in d.values()})]:
        saved=compare(name,ids,a,b)
        if name in ['development','fresh']:red.append(saved)
        if ids[0] in dev:print('target hits',name,hits(ids,a),hits(ids,b))
    red.append(hits(pub,b)-hits(pub,a))
    print('candidate screen',ok and min(red)>=0 and max(red)>0,red)
    for k in sorted(d):
        v,w=len(a[k]['path']),len(b[k]['path'])
        if v!=w or (k in dev and w>d[k][1]):
            print('delta',k,d[k][2],d[k][1] if k in dev else '-',v,w,a[k]['lower'],route(a[k]),a[k]['updates'].strip(),'vs',b[k]['updates'].strip())
    def cap(k):return min(len(a[k]['path']),len(b[k]['path']),d[k][1])
    if prep:
        with open('check.in','w')as f:
            for k in fresh:print(k,cap(k),*d[k][0],file=f)
        return
    z=fixed('verify',d,{k:cap(k)for k in fresh},3)
    best={k:min([cap(k)]+[len(z[k,j]['path'])for j in range(3) if z[k,j]['path']])for k in fresh}
    print('extra shorter',[(k,cap(k),best[k])for k in fresh if best[k]<cap(k)])
    for group in ['all','uniform','walk80','walk300','md96']:
        sub=[k for k in fresh if group=='all' or d[k][2]==group]
        for name,x in [('control',a),('model',b)]:
            exc=[len(x[k]['path'])-best[k]for k in sub]
            assert min(exc)>=0 and all(int(x[k]['lower'])<=best[k] for k in sub)
            print('pool',group,name,len(sub),exc.count(0),'mean',round(sum(exc)/len(sub),6),'max',max(exc),'certified',sum(int(x[k]['lower'])==len(x[k]['path']) for k in sub))
def public(tag):
    d=load_known()
    a=timed(tag,d,d)
    for group in ['deepcubea496','korf50']:
        ids=[k for k in d if d[k][2]==group]
        misses=[(k,len(a[k]['path'])-d[k][1])for k in ids if len(a[k]['path'])!=d[k][1]]
        print(tag,group,len(ids)-len(misses),'/',len(ids),misses)
        stats(group,{k:a[k]for k in ids})
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    if 'dev' in sys.argv:dev_eval(sys.argv[-1])
    elif 'public' in sys.argv:public(sys.argv[-1])
    else:pair('prep' in sys.argv)
