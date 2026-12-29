from blind import sample
def get_best(d,a,b):
    return {i:min(len(a[i]['path']),len(b[i]['path']),d[i][1] or 181) for i in d if i>=101000}
if __name__=='__main__':
    from analyze import timed
    d,g=sample()
    both=[{i:r for t in 'AB' for i,r in timed(v+t,d,g[t]).items()}for v in ['zref','ztrial']]
    ceilings=get_best(d,*both)
    assert len(ceilings)==192
    with open('verify.in','w') as f:
        for i,l in sorted(ceilings.items()):print(i,l,*d[i][0],file=f)
