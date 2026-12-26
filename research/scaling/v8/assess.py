from test import *
rows=list(csv.DictReader(open('ablation.csv')))
labels=['all','no threshold','no uphill','random cut','old rank']
base={}
assert len(rows)==80
for i,label in enumerate(labels):
    xs=[r for r in rows if int(r['removed'])==i]
    assert all(int(r['expanded'])==2600000 for r in xs)
    v={int(r['case']):int(r['length']) for r in xs}
    if i==0:base=v
    else:report(v,base,label+' -> full')
