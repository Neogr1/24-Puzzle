from evaluate import *
def inspect(name,tag,arms,budget):
    b,d=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*len(arms) and {(int(r['case']),int(r['model']))for r in rows}=={(i,a)for i in b for a in arms}
    for r in rows:
        i=int(r['case'])
        assert len(r['path'])==int(r['length']) and int(r['public'])==d[i]
        if budget:assert int(r['expanded'])==budget,(i,r['expanded'])
        else:assert float(r['seconds'])<5
        check(b[i],r['path'],7)
    print(name,len(rows),'paths ok')
    if name in ('final','speed'):
        for label,ids in [('all',b),('public',[i for i in b if i<1000]),('uniform',[i for i in b if i>=1000])]:
            cols=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a and int(r['case']) in ids}for a in arms]
            report(*cols,label)
            if label=='public':report({i:d[i]for i in ids},cols[1],'DeepCubeA')
        print('expanded',*[sum(int(r['expanded'])for r in rows if int(r['model'])==a)for a in arms])
    return b
dev=inspect('switch','dev',[0,1,2,3,11,12,13,22,32,42],1300000)
inspect('space','dev',[0,1,2,4,5,12,13,22,25,42,45,51,54,61,64,71,74],1300000)
inspect('momentum','dev',[0,2,3,6,7,12,13,16,17,22,23,26,27,32,36],1300000)
dev2=inspect('gate','dev2',[0,12,32,100,200,300,400,600,700,800,212,312,1000,2000,3000],1600000)
inspect('adapt','dev',[0,1,3,6,13,16,22,24,32,34,41,43,56,58],1300000)
final=inspect('final','final',[0,32],0)
used=set(map(tuple,list(dev.values())+list(dev2.values())))
used.update(tuple(map(int,line.split()[:-1]))for line in open('../v9/strong.txt'))
assert not used.intersection(map(tuple,final.values()))
print('dev/training overlap zero')
used.update(map(tuple,final.values()))
speed=inspect('speed','speed',[0,5],0)
assert not used.intersection(map(tuple,speed.values()))
rows=list(csv.DictReader(open('perf.csv')))
assert len(rows)==144
for i,b in dev.items():
    group=[r for r in rows if int(r['case'])==i]
    assert {(int(r['trial']),r['model'])for r in group}=={(j,k)for j in (0,1) for k in ['base','cache','core']}
    assert len({r['path']for r in group})==1
    for r in group:
        assert int(r['length'])==len(r['path']) and int(r['expanded'])==1300000
        check(b,r['path'],7)
print('perf',len(rows),'paths identical across versions for each board')
