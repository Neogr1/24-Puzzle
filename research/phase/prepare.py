import sys, csv, pathlib,random
def read(path):
    rows=[r for f in sorted(pathlib.Path(path).glob('rev8_*.csv')) for r in csv.DictReader(f.open())]
    return sorted(rows,key=lambda r:int(r['case']))
d=read(pathlib.Path(sys.argv[1])/'deepcubea496_30s')
assert len(d)==496
failed=[r for r in d if r['length']!=r['known_optimal']]
exact=[r for r in d if r['length']==r['known_optimal']]
def gap(r): return int(r['beam_seed'])-max(int(r['forward_lower']),int(r['inverse_lower']))
exact.sort(key=lambda r:(-gap(r),int(r['case'])))
assert len(failed)==42
cases=failed+exact[:18]
rng=random.Random(241222)
rng.shuffle(cases)
for r in cases:print(r['case'],r['known_optimal'],r['board'])
