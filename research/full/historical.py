"""Optional verification against archived controls on different machines."""
from analyze import readpublic,DIR,ROOT,load,report
from score import replay
from pathlib import Path
import csv,sys
src=readpublic(ROOT/'benchmarks/deepcubea496.txt')
name,arm,archive=sys.argv[1:]
arm=int(arm)
data=load([DIR/(name+'.csv')],src,[arm])
for path in sorted(Path(archive).glob(('guard100' if arm==9 else 'rev8')+'_*.csv')):
    for r in csv.DictReader(path.open()):
        i=int(r['case']); k,b=src[i]
        assert 0 not in data[i] and int(r['known_optimal'])==k and list(map(int,r['board'].split()))==b
        replay(b,r['path'])
        assert len(r['path'])==int(r['length'])>=k
        data[i][0]=r
assert all(0 in v for v in data.values())
for group in ('all','outside screen','outside pilots','distance<98','distance>=98','no early corner'):
    skip={int(l.split()[0]) for l in open(DIR/'screen.in')}
    pilot={int(l.split()[0]) for l in open(ROOT/'benchmarks/relative_phase/pilot.in')}
    def keep(i):
        if group=='all':return True
        if group=='outside screen':return i not in skip
        if group=='outside pilots':return i not in skip|pilot
        if group=='distance<98':return src[i][0]<98
        if group=='distance>=98':return src[i][0]>=98
        return arm==11 and int(data[i][0]['corner_cut'])<0
    keys=[i for i in data if keep(i)]
    if not keys:continue
    a=[int(data[i][0]['length'])-src[i][0] for i in keys]
    b=[int(data[i][arm]['length'])-src[i][0] for i in keys]
    delta=[x-y for x,y in zip(a,b)]
    print(group,len(keys),'exact',a.count(0),b.count(0),'extras',sum(a),sum(b),'W/T/L',sum(x>0 for x in delta),delta.count(0),sum(x<0 for x in delta))
