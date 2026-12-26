from audit import *
def compare_sets(rows):
    d={int(x['case']):int(x['public'])for x in rows}
    x,y=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a}for a in [0,63]]
    assert x.keys()==y.keys()==d.keys() and len(x)*2==len(rows)
    z={i:min(x[i],y[i]) for i in x}
    t=max(sum(float(r['seconds'])for r in rows if int(r['case'])==i)for i in x)
    assert t<10.0
    print('max seconds',t,'totals',*[sum(a.values())for a in [d,x,y,z]])
    report(d,z,'two runs vs public')
    report(x,z,'two runs vs v8')
    report(y,z,'two runs vs v9')
    print('winner v8/tie/v9',sum(x[i]<y[i] for i in x),sum(x[i]==y[i]for i in x),sum(x[i]>y[i]for i in x))
    print('paths identical',sum(len({r['path'] for r in rows if int(r['case'])==i})==1 for i in x))
new=audit('p0_1_2','p0_1_2',True)
compare_sets(new)
old=[r for tag in ('p11','p9_10')for r in csv.DictReader(open(tag+'.csv'))]
assert not {r['case'] for r in new}&{r['case']for r in old}
print('all')
compare(new+old)
compare_sets(new+old)
for name,rs in [('replication',new),('combined',new+old)]:
    states,_=public(7,root)
    for harder in (False,True):
        def md(a):return sum(abs(i%7-t%7)+abs(i//7-t//7) for i,t in enumerate(a) if t!=48)
        group=[r for r in rs if (md(states[int(r['case'])])>=200)==harder]
        print(name,'MD >= 200' if harder else 'MD < 200')
        compare(group)
        compare_sets(group)
