from fit_edges import np,read,encode
import sys
base=read('research/rank/weights.txt')
hard=read('research/neighbors/edges.txt')
easy=read('research/neighbors/easy.txt')
for path in sys.argv[1:]:
    x=encode(np.fromfile(path,dtype=np.uint8).reshape(-1,28)[648000:])
    print(path)
    for key,w in [('base',base),('easy',easy),('hard',hard),('equal',easy+hard),('hard*3+easy',3*hard+easy),('hard*3+base',3*hard+base)]:
        v=x@w
        print(key,round(np.mean((v>0)+.5*(v==0)),6))
