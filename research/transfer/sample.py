"""Development cases selected before testing alternative scorers."""
from pathlib import Path
import csv,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'cross'))
from compact import rows,ROOT
data=ROOT/'benchmarks/relative_cross'
out=ROOT/'benchmarks/relative_transfer'
def selected():
    boards={i:(k,b)for i,k,*b in rows()}
    def read(n):
        return list(csv.DictReader(open(data/f'compact_{n}.csv')))
    known={}
    for j in [1,2,3]:
        for r in read(j):
            i=int(r['case'])
            k,b=boards[i]
            if int(r['length'])>k:known[i%10000]=(k+2,b)
    assert len(known)==9
    yield from ((i,u,*b)for i,(u,b) in sorted(known.items()))
    lengths={}
    for r in read(4):
        i=int(r['case'])
        lengths.setdefault(i,[]).append(int(r['length']))
    assert len(lengths)==262
    for i,v in sorted(lengths.items()):
        if min(v)!=max(v):yield i,max(v),*boards[i][1]
if __name__=='__main__':
    for x in selected():print(*x)
