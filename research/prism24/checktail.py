from data24 import R,develop,route,sys
from measure import fixed
from learn import pool
def validate_window():
    d,old,_=develop()
    a=fixed('gridres',d,{k:x+2 for k,(_,x,_)in d.items()},len(pool))
    ids=sorted(k for k in d if int(old[k]['opening'])>d[k][1] and not any(a[k,j]['path'] for j in range(len(pool))))
    nr=len((R/'window.cfg').read_text().splitlines())
    b=fixed('restoration',d,{k:d[k][1]+2 for k in ids},nr)
    for k in ids:
        print('tail',k,route(old[k]),sorted((int(b[k,j]['expanded']),j) for j in range(nr)if b[k,j]['path']))
if __name__=='__main__':validate_window()
