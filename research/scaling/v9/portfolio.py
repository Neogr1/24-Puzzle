"""Solve 48-puzzles without a reference dataset. Run one board per input line."""
import argparse,csv,subprocess,sys
from pathlib import Path
base=Path(__file__).resolve().parent
def solve(board,version,seconds):
    exe=base/f'local{version}'
    p=subprocess.run([str(exe),'7',str(seconds),'11' if version==8 else '63'],
        cwd=base.parent/f'v{version}',input='1 1 '+' '.join(map(str,board))+'\n',
        text=True,capture_output=True,check=True)
    r,=csv.DictReader(p.stdout.splitlines())
    if int(r['length'])<0:return None,float(r['seconds'])
    a=board.copy();z=a.index(48)
    for ch in r['path']:
        q=z+dict(U=-7,D=7,L=-1,R=1)[ch]
        if not 0<=q<49 or abs(z//7-q//7)+abs(z%7-q%7)!=1:raise ValueError('illegal step')
        a[z],a[q]=a[q],a[z];z=q
    if a!=list(range(49)) or len(r['path'])!=int(r['length']):raise ValueError('invalid path')
    return r['path'],float(r['seconds'])
if __name__=='__main__':
    opt=argparse.ArgumentParser(description=__doc__)
    opt.add_argument('--mode',choices=['v8','v9','both'],default='both')
    args=opt.parse_args()
    out=csv.writer(sys.stdout,lineterminator='\n')
    out.writerow(['case','version','length','search_seconds','path'])
    for i,line in enumerate(sys.stdin,1):
        if not line.strip():continue
        b=list(map(int,line.split()))
        if sorted(b)!=list(range(49)):raise ValueError(f'case {i}: expected a permutation of 0..48')
        if sum(t>u for j,t in enumerate(b)if t!=48 for u in b[j+1:])%2:raise ValueError(f'case {i}: unsolvable board')
        elapsed=0;found=[]
        for version in ([8,9] if args.mode=='both' else [int(args.mode[1])]):
            path,duration=solve(b,version,4.7)
            elapsed+=duration
            if path is not None:found.append((len(path),version,path))
        if not found:out.writerow([i,'none',-1,elapsed,''])
        else:
            length,v,p=min(found)
            out.writerow([i,f'v{v}',length,round(elapsed,6),p])
        sys.stdout.flush()
