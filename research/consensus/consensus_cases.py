from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
ARCHIVE = ROOT / "benchmarks/consensus"
sys.path.insert(0, str(ROOT / "research/relay"))
from paired import batch, previous_boards, uniform, generate
from feedback_timed import cases
from evaluate import replay
from bench import all_inputs, random_boards, sign


def diagnostics():
    old = batch()
    return [old[i] for i in (9,20,74,134,142,143,5,21)]


def screening():
    return diagnostics() + batch()[96:132] + cases()[1:48]


def paired_cases():
    old = batch()
    seen = previous_boards() | {tuple(b) for b in uniform()}
    seen.update(tuple(b) for *_, b in old + cases())
    for fn in (all_inputs,random_boards):
        seen.update(tuple(b) for _,_,*b in fn())
    fresh = [('uniform', i, None, b) for i, (_, _, *b) in enumerate(generate(90, 2027010202))]
    assert len({tuple(b) for *_, b in fresh} - seen) == len(fresh) == 90
    # Three prior losses, two prior wins and the original fork regression.
    guards = [('guard', i, None, old[i][-1]) for i in (9,20,74,5,21)]
    rows = fresh + old[96:144] + guards + [old[-1]]
    assert len(rows) == len({tuple(b) for *_, b in rows}) == 144
    return rows


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('assertions required')
    for *_, board in {'dev': diagnostics, 'probe': screening, 'timed': paired_cases}[sys.argv[1]]():
        print(*board)
