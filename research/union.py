"""Hindsight only. Arguments: Rev8 run dir, three other run dirs, then local CSVs."""
from path_audit import walk
import sys,csv,pathlib,collections
def read(root,pattern):
    return [r for f in pathlib.Path(root).glob('deepcubea496_*s/'+pattern) for r in csv.DictReader(f.open())]
root=sys.argv[1]
ref={'D'+r['case']:r for r in read(root,'rev8_*.csv')}
assert len(ref)==496
board={r['board']:i for i,r in ref.items()}
orig={i:int(r['length']) for i,r in ref.items()}
opt={i:int(r['known_optimal']) for i,r in ref.items()}
archive=orig.copy()
for d in sys.argv[1:5]:
    for r in read(d,'*.csv'):
        i=board[r['board']]
        walk(r['board'],r['path'])
        archive[i]=min(archive[i],len(r['path']))
def stats(x):return collections.Counter(x[i]-opt[i] for i in x)
print('archives',stats(archive))
cur=orig.copy()
for f in sys.argv[5:]:
    for i,w,k,p,u,n,t,path in csv.reader(open(f)):
        if not i.startswith('D') or not path:continue
        assert int(u)==orig[i]
        walk(ref[i]['board'],path)
        assert opt[i]<=len(path)<orig[i]
        cur[i]=min(cur[i],len(path))
    combined={i:min(cur[i],archive[i]) for i in cur}
    print(f,'cumulative new + Rev8',stats(cur),'all union',stats(combined),'better than archive',sorted(i for i in cur if cur[i]<archive[i]))
