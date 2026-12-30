"""Follow up on the old 32768-wide, 8-step forward start on long plateaus."""
from data24 import R,develop,route,dump,sys
from measure import fixed
widths=[4096,8192,12288,16384,20480,24576,28672,32768]
def plateau():
    d,old,_=develop()
    keys=sorted(k for k in d if route(old[k])==5)
    assert len(keys)==8
    if 'prep' in sys.argv:
        dump('plateau',d,keys,True)
        return
    limits={k:d[k][1]+2 for k in keys}
    a=fixed('widths',d,limits,len(widths))
    for j,w in enumerate(widths):
        print('width',w,'hits',[k for k in keys if a[k,j]['path']],'expansions',sum(int(a[k,j]['expanded'])for k in keys))
if __name__=='__main__':plateau()
