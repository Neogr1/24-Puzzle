import csv,sys,zipfile,collections
from rev8_gap_profile import read,repo,replay
data=read(sys.argv[1])
with zipfile.ZipFile(sys.argv[1]) as z:
    def rows(tag):
        return {int(r['case']):r for f in z.namelist() if f.startswith('deepcubea496_30s/'+tag+'_') and f.endswith('.csv') for r in csv.DictReader(z.read(f).decode().splitlines())}
    a=rows('rev8');b=rows('warm2')
controls=sorted(i for i,(_,e,_) in data.items() if e==0)[:42]
for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
    if not line or line.startswith('#'):continue
    i,d,*board=map(int,line.split())
    if i not in controls and not data[i][1]:continue
    x,y=a[i]['path'],b[i]['path']
    if not replay(board,y) or len(y)<d:raise ValueError(i)
    print(i,d,x,y,b[i]['seconds'],*board)
