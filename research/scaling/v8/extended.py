from test import *
states,d=source(7,'p9_10_11')
initial={int(r['case']):int(r['length'])for tag in ['first','second']for r in csv.DictReader(open(tag+'.csv'))if int(r['model'])==11}
xs=[r for tag in ['continue','continue2']for r in csv.DictReader(open(tag+'.csv'))]
assert len(xs)==len(states)==123
v={}
for x in xs:
    i=int(x['case']);assert i not in v
    check(states[i],x['path'],7)
    assert int(x['first'])==initial[i] and len(x['path'])==int(x['length'])<=initial[i]
    assert d[i]==int(x['public']) and float(x['total_seconds'])<=10
    v[i]=int(x['length'])
report(d,v,'10s vs public')
report(initial,v,'10s vs 5s')
print('totals',sum(d.values()),sum(initial.values()),sum(v.values()),'max cumulative seconds', max(float(r['total_seconds']) for r in xs))
