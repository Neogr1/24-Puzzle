"""Primary candidate 19, versus 9. Secondary comparisons 17 and 18.
Keep the previous 640 intact and add 160 boards after freezing all scores.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'diversity'))
from corpus import corpus,generate,ROOT
def boards():
    inputs=list(corpus())
    assert len(inputs)==640
    seen={tuple(map(int,s.split()[2:])) for s in (ROOT/'research/rank/training.txt').read_text().splitlines()}
    seen.update(tuple(b) for i,k,*b in generate())
    seen.update(tuple(b) for i,k,*b in inputs)
    yield from inputs
    for i,k,*b in generate(160,202612221758):
        assert tuple(b) not in seen
        seen.add(tuple(b))
        yield i+2000,k,*b
if __name__=='__main__':
    for row in boards():print(*row)
