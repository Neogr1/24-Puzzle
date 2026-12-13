import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
a=load_rows(root,'mix3wide',cases);b=load_rows(root,'wideppsr',cases)
def q(r):return r['length'] if r['found'] else float('inf')
rows=[r for f in root.glob('wideppsr_*.csv') for r in csv.DictReader(f.open())]
assert len(rows)==len(cases)
for r in rows:
    n=int(r['length']);old=int(r['ppsr_initial']);gain=int(r['ppsr_gain'])
    assert old-n==gain and gain>=0 and gain%2==0
print(json.dumps({'wtl':[sum(q(b[i])<q(a[i]) for i in cases),sum(q(b[i])==q(a[i]) for i in cases),sum(q(b[i])>q(a[i]) for i in cases)],'direct_improved':sum(int(r['ppsr_gain'])>0 for r in rows),'direct_gain':sum(int(r['ppsr_gain']) for r in rows),'mean_ppsr_seconds':sum(float(r['ppsr_seconds']) for r in rows)/len(rows),'max_ppsr_seconds':max(float(r['ppsr_seconds']) for r in rows)},indent=2))
