"""Retain all 800 boards and add 160 independent uniform instances after training."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'neighbors'))
from boards import boards,ROOT,generate
def all_inputs():
    data=list(boards())
    seen={tuple(map(int,s.split()[2:])) for s in (ROOT/'research/rank/training.txt').read_text().splitlines()}
    seen.update(tuple(b) for i,k,*b in generate())
    seen.update(tuple(b) for i,k,*b in data)
    yield from data
    for i,k,*b in generate(160,202612221444):
        assert tuple(b) not in seen
        seen.add(tuple(b))
        yield i+3000,k,*b
if __name__=='__main__':
    for row in all_inputs():print(*row)
