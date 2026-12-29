from pathlib import Path
import csv,sys
R=Path(__file__).resolve().parent
sys.path.insert(0,str(R.parent/'fork24'))
from prepare import data,groups,test_set,rows,newboards,db,md
from analyze import play
def dev():
    d,_=data()
    return {k:v for k,v in d.items() if k<50000}
if __name__=='__main__':
    d,_=data();d.update(test_set(d))
    with open('cal.in','w')as f:
        for group in list(groups(d).values())[:2]:
            for k in group:
                if k<50000:print(k,-1,*d[k][0],file=f)
    with open('rdev.in','w')as f,open('set36.in','w')as g:
        for k,(b,l,name)in sorted(dev().items()):
            print(k,l+2,*b,file=f)
            if name=='residual':print(k,l+2,*b,file=g)
