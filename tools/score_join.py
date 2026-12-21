"""Paired, independent Join5 vs Warm2, including difficulty bands."""
import sys
from pathlib import Path
from score_tail3 import run,audit,readlines,st,md,wtl,check
def sets():return readlines('deepcubea496'),readlines('uniform/live496')[:128]
def bands(src):
    rows,bs=audit(src,sets(),'join')
    for g in (0,1):
        ids=[i for x,i in bs if x==g]
        def row(i,m):return rows[g,i,m]
        def diff(i):return row(i,'warm')['n']-row(i,'join')['n']
        def vals(i):return [bs[g,i][1],md(bs[g,i][2]),float(row(i,'join')['prefix'])]
        print('group',g,'mean prefix',st.mean(vals(i)[2] for i in ids))
        for j,cuts in enumerate(([0,80,90,100,200],[0,60,70,80,200],[0,2,3,4,7])):
            if j==0 and g:continue
            for l,u in zip(cuts,cuts[1:]):
                s=[i for i in ids if l<=vals(i)[j]<u]
                if not s:continue
                print(['ref','md','prefix'][j],l,u,len(s),wtl([diff(i) for i in s]),'after seed',wtl([len(row(i,'join')['seed'])-row(i,'join')['n'] for i in s]))
                if g==0:
                    for m in ('warm','join'):
                        d=[row(i,m)['n']-bs[g,i][1] for i in s]
                        print(m,d.count(0),round(st.mean(100*z/bs[g,i][1] for i,z in zip(s,d)),5))
if __name__=='__main__':
    src=Path(sys.argv[1])
    run(src,Path(sys.argv[2]),sets(),'join')
    bands(src)
