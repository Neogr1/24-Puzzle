"""Solve one 7x7 board per line. Tiles 0..47 and hole 48, in row-major order."""
import argparse,csv,subprocess,sys
from pathlib import Path
def verify(a,path):
    a=a.copy();z=a.index(48)
    for m in path:
        q=z+dict(U=-7,D=7,L=-1,R=1)[m]
        if not 0<=q<49 or abs(z//7-q//7)+abs(z%7-q%7)!=1:raise ValueError('invalid step')
        a[q],a[z]=a[z],a[q];z=q
    if a!=list(range(49)):raise ValueError('incorrect endpoint')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode',choices=['original','learned'],default='original',help='Final repair strategy')
    args=parser.parse_args()
    b=[]
    for line in sys.stdin:
        if not line.strip():continue
        a=list(map(int,line.split()))
        if sorted(a)!=list(range(49)):raise ValueError('expected a permutation of 0..48')
        if sum(t>u for j,t in enumerate(a)if t!=48 for u in a[j+1:])%2:raise ValueError('unsolvable')
        b.append(a)
    src=''.join(' '.join(map(str,[i,1,*a]))+'\n'for i,a in enumerate(b))
    root=Path(__file__).resolve().parent
    result=subprocess.run([str(root/'local10'),'7','4.70','0' if args.mode=='original' else '5'],text=True,cwd=root,input=src,capture_output=True,check=True)
    rows=list(csv.DictReader(result.stdout.splitlines()))
    if len(rows)!=len(b):raise RuntimeError('missing result')
    out=csv.writer(sys.stdout,lineterminator='\n');out.writerow(['case','length','search_seconds','path'])
    for i,(a,r) in enumerate(zip(b,rows)):
        if int(r['case'])!=i:raise RuntimeError('sequence error')
        if int(r['length'])>=0:verify(a,r['path'])
        out.writerow([i,r['length'],r['seconds'],r['path']])
