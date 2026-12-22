"""Freeze the policy before the fresh 94. No optimum labels for random puzzles."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'research/full'))
from fresh import generate
def corpus():
    seen={tuple(map(int,s.split()[2:])) for s in (ROOT/'research/rank/training.txt').read_text().splitlines()}
    seen.update(tuple(b) for i,k,*b in generate())
    for path in ['deepcubea496.txt','relative_full/korf.in']:
        for s in (ROOT/'benchmarks'/path).read_text().splitlines():
            if not s.strip() or s.startswith('#'):continue
            i,k,*b=map(int,s.split())
            assert len(b)==25 and tuple(b) not in seen
            seen.add(tuple(b))
            yield i,k,*b
    for i,k,*b in generate(94,202612221409):
        assert tuple(b) not in seen
        seen.add(tuple(b))
        yield i+1000,k,*b
if __name__=='__main__':
    data=list(corpus())
    assert len(data)==640
    for a in data:print(*a)
