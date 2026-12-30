"""Build the two post-hoc development schedules from their measured components."""
from data24 import R,sys
from learn import pool, dedup
win=(R/'window.cfg').read_text().splitlines()
wide=(R/'width.cfg').read_text().splitlines()[4]
def schedule(lean):
    routes=[
        [17,10,6,12],
        [win[4],win[5]],
        [win[7],1,3,8,6,20],
        [win[6],2,9],
        [win[0],win[1],5,16,2,7],
        [wide,2,12,10,4],
        [win[0],1,4,7,0,3,12,13]]
    out=['-11 0 0 0 0 0 0' if lean else '-21 0 0 96 0 0 0']
    for i,items in enumerate(routes[:6 if lean else 7]):
        out.append('-20 %d 0 0 0 0 0'%i)
        seq=items+[0,1,2,9,10,11,3,4,5,7,12,13]
        out.extend(dedup([pool[m]if type(m)==int else m for m in seq]))
    return '\n'.join(out)+'\n'
def make():
    for lean,name in enumerate(['balanced','lean']):
        s=schedule(lean)
        if 'saved' in sys.argv:assert s==(R/(name+'.cfg')).read_text()
        else:open(name+'.cfg','w').write(s)
if __name__=='__main__':make()
