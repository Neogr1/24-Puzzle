"""Use the frozen v6 results, and label this as retrospective comparison."""
from bench import *
root=Path(sys.argv[1])
states,d=public(7,root)
rows=[]
for group in (9,10):
    for r in csv.DictReader(open(f'../v6/split{group}/out7.csv')):
        if r['model']!='106':continue
        i=int(r['case'])
        assert d[i]==int(r['public']) and i%12==group
        check(states[i],r['path'],7)
        r['model']='0'
        rows.append(r)
b={int(r['case']):states[int(r['case'])]for r in rows}
assert len(b)==82
if len(sys.argv)>2:run(7,b,d,[1],4.70,'splitOld')
new=list(csv.DictReader(open('splitOld/out7.csv')))
assert len(new)==len(b)
for r in new:
    i=int(r['case'])
    assert i in b and d[i]==int(r['public']) and 0<float(r['seconds'])<=5
    assert len(r['path'])==int(r['length'])
    check(states[i],r['path'],7)
base={int(r['case']):int(r['length'])for r in rows}
now={int(r['case']):int(r['length'])for r in new}
report(base,now,'retrospective v7 vs v6')
report({i:d[i]for i in b},now,'retrospective v7 vs public')
