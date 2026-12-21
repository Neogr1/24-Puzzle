"""Fixed width 2048 check. Forward/reverse pairs share an input, so cluster by board."""
from pathlib import Path
import sys,csv,collections
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from full.score import replay,sign
DIR=Path(__file__).resolve().parents[2]/'benchmarks/relative_full'
cases={i:(k,b) for i,k,*b in (list(map(int,l.split())) for l in open(DIR/'screen.in'))}
assert len(cases)==70
table=collections.defaultdict(dict)
for f in ['screen','tiles']:
    for r in csv.DictReader(open(DIR/(f+'.csv'))):
        i=int(r['case']);k,b=cases[i]
        replay(b,r['path'])
        assert len(r['path'])==int(r['length'])>=k and int(r['opt'])==k
        key=i,int(r['first'])
        m=int(r['variant']) if f=='screen' else 3
        assert m not in table[key]
        table[key][m]=r
assert len(table)==140 and all(set(v)=={0,1,2,3} for v in table.values())
for m in [0,3,2,1]:
    errors=[int(v[m]['length'])-cases[i][0] for (i,f),v in table.items()]
    sec=sum(float(v[m]['seconds']) for v in table.values())
    print('arm',m,errors.count(0),sum(errors),round(sec,3))
    if m==1:continue
    delta=[sum(int(table[i,f][m]['length'])-int(table[i,f][1]['length']) for f in (0,181)) for i in cases]
    w,l=sum(x>0 for x in delta),sum(x<0 for x in delta)
    print('both directions per input, full model against arm',m,w,70-w-l,l,sign(w,l))
