"""The known optimum is used only for scoring the returned paths."""
import csv
import sys
from statistics import mean
from open_access import all_inputs, dest, replay

def public():
    boards = {i:(k,b) for i,k,*b in all_inputs() if i<=1050}
    assert set(boards)==set(range(1,497))|set(range(1001,1051))
    return boards

def audit(path):
    boards=public()
    extra={}
    with open(path) as stream:
        for row in csv.DictReader(stream):
            i=int(row['case'])
            opt,b=boards[i]
            assert i not in extra and int(row['mode'])==0 and int(row['width'])==2048
            assert int(row['expanded'])>0 and 0<len(row['path'])<181
            replay(b,row['path'])
            extra[i]=len(row['path'])-opt
            assert extra[i]>=0 and extra[i]%2==0
    assert extra.keys()==boards.keys()
    for lo,hi in [(1,496),(1001,1050)]:
        errors=[extra[i] for i in range(lo,hi+1)]
        print(hi,'exact',errors.count(0),'within 2',sum(e<=2 for e in errors),
              'mean extra',mean(errors),'max',max(errors),
              'mean length',mean(boards[i][0]+extra[i] for i in range(lo,hi+1)))

if __name__=='__main__':
    if not __debug__: raise RuntimeError('assertions required')
    if len(sys.argv)==1:
        for i,(_,b) in public().items():print(i,181,*b)
    else:
        audit(dest/'public_access.csv' if sys.argv[1]=='--archive' else sys.argv[1])
