"""Count narrower witnesses from post-selection. These are not 30-second trials."""
from boards import boards,ROOT
from analyze import dump,replay
import csv,sys,collections
base=ROOT/'benchmarks/relative_diversity'
inputs={i:(k,b) for i,k,*b in boards()}
upper={int(r['case']):int(r['length']) for r in csv.DictReader(open(base/'arm_12.csv'))
       if int(r['opt'])>=0 and r['opt']!=r['length']}
assert set(upper)=={41,143,172,1018}
dest=base/'rescue.csv'
groups=collections.defaultdict(dict)
expected={(f,0,m,16384) for f in (0,181,8,-8,16,-16) for m in range(3)}
expected.update((0,t,m,16384) for t in (8,16,24,32) for m in range(3))
expected.update((f,0,m,32768) for f in (0,181) for m in range(3))
for p in sys.argv[1:] or [dest]:
    for r in csv.DictReader(open(p)):
        i=int(r['case'])
        assert int(r['upper'])==upper[i]
        key=tuple(int(r[k]) for k in ('first','period','variant','width'))
        assert key in expected and key not in groups[i]
        groups[i][key]=r
        if r['path']:
            k,b=inputs[i]
            assert k==len(r['path'])<upper[i]
            replay(b,r['path'])
assert groups.keys()==upper.keys() and all(d.keys()==expected for d in groups.values())
rows=[]
for i in sorted(groups):
    winners=[key for key,r in groups[i].items() if r['path']]
    print(i,len(winners),'of',len(expected),'found a shorter path',sorted(winners))
    rows.extend(groups[i][key] for key in sorted(expected))
if sys.argv[1:]:dump(rows,dest)
