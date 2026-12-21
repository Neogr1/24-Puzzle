"""Descriptive strata only. Reference lengths must never enter runtime selection."""
import sys
from pathlib import Path
from score_tail3 import audit,md,wtl,st
from score_tail4 import independent
def bands(src,candidate):
    rows,bs=audit(src,None if candidate=='backbeam' else independent(),candidate)
    for g in (0,1):
        for key in ('ref','MD'):
            if g and key=='ref':continue
            cuts=[0,80,90,100,200] if key=='ref' else [0,60,70,80,200]
            for lo,hi in zip(cuts,cuts[1:]):
                ids=[i for (group,i),(j,r,b) in bs.items() if group==g and lo<=(r if key=='ref' else md(b))<hi]
                if not ids:continue
                print(candidate,g,key,lo,hi,len(ids),wtl([rows[g,i,'warm']['n']-rows[g,i,candidate]['n'] for i in ids]))
                if not g:
                    for m in ('warm',candidate):
                        d=[rows[g,i,m]['n']-bs[g,i][1] for i in ids]
                        print(m,'exact',d.count(0),'mean extra',round(st.mean(d),5),'error %',round(st.mean(100*v/bs[g,i][1] for i,v in zip(ids,d)),5))
if __name__=='__main__':
    bands(Path(sys.argv[1]),'backbeam')
    if len(sys.argv)>2:bands(Path(sys.argv[2]),'join')
