"""Check the quantized C++ score differences on every pair."""
from fit_edges import np,encode,read
import sys
rows=np.fromfile(sys.argv[1],dtype=np.uint8).reshape(-1,28)
scores=np.fromfile(sys.argv[2],dtype='i').reshape(-1,2)
assert len(rows)==len(scores)*2==720000
w=read('research/neighbors/edges.txt')
for x,y in zip(np.array_split(rows,72),np.array_split(scores,72)):
    assert np.array_equal(encode(x)@w,y[:,1]-y[:,0])
print(len(scores),'score differences match')
