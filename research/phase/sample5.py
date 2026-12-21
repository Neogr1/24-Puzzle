import glob,csv,sys,random
from pathlib import Path
rng=random.Random(240005)
exclude={int(line.split()[0]) for line in open('pilot.in')}
def choose(path,n,offset):
    rows=sorted([r for f in path.glob('rev8_*.csv') for r in csv.DictReader(f.open()) if int(r['case'])+offset not in exclude],key=lambda r:int(r['case']))
    return [(int(r['case'])+offset,r['known_optimal'],r['board']) for r in rng.sample(rows,n)]
cases=choose(Path(sys.argv[1])/'deepcubea496_30s',56,0)+choose(Path(sys.argv[2])/'korf50_30s',14,1000)+choose(Path(sys.argv[2])/'own_uniform100_30s',14,2000)
rng.shuffle(cases)
for c in cases:print(*c)
