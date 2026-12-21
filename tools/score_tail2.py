"""New boards, fixed second comparison."""
import random,sys
from pathlib import Path
from score_tail import run,readlines,cases,check
policies=('live','forward','reverse','backbeam','join')
def panel():
    skip=set(random.Random(20261221).sample(range(496),128))
    pub=readlines('deepcubea496')
    ids=random.Random(20261222).sample([i for i in range(496) if i not in skip],128)
    sets=([pub[i] for i in ids],readlines('uniform/reserve496')[192:384])
    check(all(len(set(x+y))==len(x)+len(y) for x,y in zip(cases(),sets)),'overlap')
    return sets
if __name__=='__main__':run(Path(sys.argv[1]),Path(sys.argv[2]),panel(),policies)
