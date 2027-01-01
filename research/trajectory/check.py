"""Bit-for-bit agreement of held-out Python features and C++ rank differences."""
from io import BytesIO
from pathlib import Path
import subprocess
import sys
from train import features, read, np, SPLIT

def check(source, binary, folder):
    raw = np.fromfile(source, dtype='u1').reshape(300*800,86)[SPLIT:]
    rows = raw[:,:84].reshape(-1,3,28)
    x, u = features(rows,2), features(rows,0)
    for tag in ['pair','trace','strong']:
        table = Path(folder)/(tag+'.txt')
        q = read(table)
        output = subprocess.run([binary,table],input=raw.tobytes(),stdout=subprocess.PIPE,check=True)
        scores = np.loadtxt(BytesIO(output.stdout), dtype=int)
        if not np.array_equal(scores,np.column_stack((x@q,u@q))):
            raise ValueError('C++ score mismatch: '+tag)
        print(tag,len(scores),'held-out triples match')

if __name__=='__main__':
    check(*sys.argv[1:])
