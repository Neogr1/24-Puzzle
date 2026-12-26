from evaluate import *
for name,tag,arms in [('pilot','dev',5),('paired','paired',3)]:
    b,d=source(7,tag)
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==len(b)*arms and {(int(r['case']),int(r['model']))for r in rows}=={(i,a)for i in b for a in range(arms)}
    for r in rows:
        i=int(r['case'])
        assert len(r['path'])==int(r['length']) and float(r['seconds'])<5 and int(r['public'])==d[i]
        check(b[i],r['path'],7)
    print(name,len(rows),'paths ok')
    if tag=='dev':continue
    for label,ids in [('all',b),('public',[i for i in b if i<1000]),('uniform',[i for i in b if i>=1000])]:
        cols=[{int(r['case']):int(r['length'])for r in rows if int(r['model'])==a and int(r['case']) in ids}for a in range(3)]
        for a,c in [(0,1),(0,2),(1,2)]:report(cols[a],cols[c],f'{label} {a} to {c}')
