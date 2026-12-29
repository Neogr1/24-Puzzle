from prepare import R,play,data,groups,test_set
from pathlib import Path
from statistics import mean
import sys,csv
def read(tag):
    files=sorted(Path('.').glob(tag+'_[0-7].csv')) if 'saved' not in sys.argv else []
    if not files:files=[R/(tag+'.csv')]
    a=[r for f in files for r in csv.DictReader(f.open())]
    a.sort(key=lambda r:(int(r['id']),int(r.get('arm',0))))
    for r in a:
        if 'updates' in r:r['updates']=r['updates'].strip()
    if files and 'combine' in sys.argv:
        with open(tag+'.csv','w')as f:
            writer=csv.DictWriter(f,list(a[0]),lineterminator='\n')
            writer.writeheader();writer.writerows(a)
    return a
def fixed(tag,d,ids,m):
    a=read(tag)
    table={(int(r['id']),int(r['arm'])):r for r in a}
    assert len(a)==len(ids)*m and set(table)=={(k,j)for k in ids for j in range(m)}
    for (i,j),r in table.items():
        p=r['path']
        if p:assert play(p,d[i][0])==tuple(range(25)) and len(p)<=d[i][1]
        assert int(r['expanded'])>0
    return table
def diagnostics(d,paths):
    probe=fixed('loss',d,paths,19)
    for i in sorted(paths):
        print('witness',i,'lost/gap',[(int(probe[i,j]['lost']),int(probe[i,j]['gap']))for j in range(9)],'successful',[j for j in range(19)if probe[i,j]['path']])
    hard={i for i,v in d.items()if v[2]=='residual'}
    rows=fixed('screen',d,hard,12)
    for k in hard:
        for j in range(4):
            assert rows[k,j]['path']==rows[k,j+4]['path']
        assert rows[k,0]['path']==rows[k,8]['path']
    for mask in [range(4),range(4,8),range(8,12)]:
        group=[rows[i,j] for i in hard for j in mask]
        print('modes',list(mask),'nodes',sum(int(r['expanded'])for r in group),'seconds',round(sum(float(r['seconds']) for r in group),4),'recovered',len({r['id']for r in group if r['path']}))
    for j in range(12):
        sub=[rows[i,j] for i in hard]
        print(j,sum(int(r['expanded']) for r in sub),sorted(int(r['id'])for r in sub if r['path']))
def timed(tag,d,ids):
    a=read(tag)
    assert len(a)==len(ids) and {int(r['id']) for r in a}==set(ids)
    out={}
    for r in a:
        i=int(r['id']);s=r['path'];b,ref,name=d[i]
        assert s and play(s,b)==tuple(range(25)) and int(r['lower'])<=len(s)
        assert 0<float(r['seconds']) and int(r['rss_kib'])>0 and int(r['expanded'])>0
        assert int(r['updates'].split()[-1].split('=')[1])==len(s)
        if name=='public':assert len(s)>=ref
        out[i]=r
    return out
def compare(d,a,b):
    assert set(a)==set(b)
    for model,r in [('ref',a),('trial',b)]:
        print(model,len(r),'max seconds, KiB',max(float(x['seconds']) for x in r.values()),max(int(x['rss_kib']) for x in r.values()),'late',sum(float(x['seconds'])>5 for x in r.values()),'nodes',sum(int(x['expanded']) for x in r.values()))
    for name in ('residual','public','uniform','walk80','walk300','md90','new','all'):
        ids=sorted(i for i in a if d[i][2]==name or name=='all' or (name=='new' and i>=81000))
        if not ids:continue
        x,y=[[len(r[i]['path'])for i in ids]for r in (a,b)]
        delta=[l-m for l,m in zip(x,y)]
        print(name,len(ids),round(mean(x),5),round(mean(y),5),'W/T/L',sum(q>0 for q in delta),delta.count(0),sum(q<0 for q in delta),'saved',sum(delta))
        if name in ('public','residual'):
            for lengths in x,y:
                print('match or shorter',sum(l<=d[i][1]for i,l in zip(ids,lengths)),'max excess',max(l-d[i][1]for i,l in zip(ids,lengths)))
        if name=='all':
            for i,l,m in zip(ids,x,y):
                if l!=m or i in (351,71019):print(i,l,m,a[i]['began'],b[i]['began'],b[i]['updates'])
def main():
    if not __debug__:raise RuntimeError('assertions required')
    d,refs=data()
    diagnostics(d,refs)
    if 'dev' in sys.argv:return
    d.update(test_set(d));g=groups(d)
    for k in ['AB','X']:
        x,y=[{i:r for t in k for i,r in timed(v+t,d,g[t]).items()}for v in ['ref','trial']]
        compare(d,x,y)
if __name__=='__main__':main()
