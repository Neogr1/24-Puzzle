import sys,csv,zipfile
from rev8_gap_profile import read,repo
data=read(sys.argv[1])
with zipfile.ZipFile(sys.argv[1]) as z:
    paths={int(r['case']):r['path'] for f in z.namelist() if f.startswith('deepcubea496_30s/rev8_') and f.endswith('.csv') for r in csv.DictReader(z.read(f).decode().splitlines())}
controls=sorted(i for i,(_,e,_) in data.items() if e==0)[:42]
for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
    if not line or line.startswith('#'):continue
    i,d,*b=map(int,line.split())
    if i in controls or data[i][1]:print(i,d,paths[i],*b)
