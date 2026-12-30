"""Follow-up on unsolved examples, keeping bounded trials out of the timed score."""
from learn import pool,n,fit,dedup,render
from data24 import R,sys,develop,dump,route
from measure import fixed
def extra():
    d,old,_=develop()
    a=fixed('gridres',d,{k:x+2 for k,(_,x,_)in d.items()},n)
    live=sorted(k for k in d if int(old[k]['opening'])>d[k][1])
    ids=[k for k in live if not any(a[k,j]['path'] for j in range(n))]
    print('uncovered',ids)
    if 'prep' in sys.argv:
        dump('missing',d,ids,True)
        return
    lines=(R/'extra.cfg').read_text().splitlines()
    z=fixed('repair',d,{k:d[k][1]+2 for k in ids},len(lines))
    for k in ids:
        hits=sorted((int(z[k,j]['expanded']),j)for j in range(len(lines)) if z[k,j]['path'])
        print('recovery',k,'class',route(old[k]),hits)
    return ids,z
if __name__=='__main__':extra()
