"""Validation on boards excluded from both tail comparisons."""
import sys,random
from pathlib import Path
from score_tail3 import readlines,cases,panel,check,run
def independent():
    public=readlines('deepcubea496')
    used=set(cases()[0])|set(panel()[0])
    fresh=[x for x in public if x not in used]
    random.Random(20261223).shuffle(fresh)
    other=readlines('uniform/reserve496')[384:]
    check(len(fresh)==240 and len(other)==112 and not (set(other)&set(cases()[1]+panel()[1])),'overlap')
    return fresh,other
if __name__=='__main__':
    run(Path(sys.argv[1]),Path(sys.argv[2]),independent(),'join')
