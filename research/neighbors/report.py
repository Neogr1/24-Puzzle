"""Recheck paths, then aggregate forward and reverse trials by input."""
from pathlib import Path
import csv,collections,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'full'))
from score import replay,sign
root=Path(__file__).resolve().parents[2]/'benchmarks'
cases={i:(k,b) for i,k,*b in (list(map(int,l.split())) for l in open(root/'relative_full/screen.in'))}
assert len(cases)==70
table=collections.defaultdict(dict)
for r in csv.DictReader(open(sys.argv[1] if len(sys.argv)>1 else root/'relative_diversity/edges.csv')):
    i=int(r['case']);k,b=cases[i]
    replay(b,r['path'])
    assert len(r['path'])==int(r['length'])>=k and int(r['opt'])==k
    key=i,int(r['first'])
    m=int(r['variant'])
    assert m not in table[key]
    table[key][m]=r
assert len(table)==140 and all(set(v)=={0,1,2,3} for v in table.values())
for m in range(4):
    errors=[int(v[m]['length'])-cases[i][0] for (i,f),v in table.items()]
    sec=sum(float(v[m]['seconds']) for v in table.values())
    exp=sum(int(v[m]['expanded']) for v in table.values())
    print('arm',m,'matched',errors.count(0),'total extra',sum(errors),'seconds',round(sec,3),'expanded',exp)
    for base in range(m):
        delta=[sum(int(table[i,f][base]['length'])-int(table[i,f][m]['length']) for f in (0,181)) for i in cases]
        w,l=sum(x>0 for x in delta),sum(x<0 for x in delta)
        print('  vs',base,'both directions, W/T/L',w,70-w-l,l,'p',sign(w,l))
