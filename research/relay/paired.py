"""Time paired real solves on a fresh sample, then recheck past failures."""
import csv
import sys
from pathlib import Path

from experiment import ARCHIVE, cases, generate, previous_boards, uniform, audit


def batch():
    old = cases()
    seen = previous_boards() | {tuple(b) for b in uniform()} | {tuple(b) for *_, b in old}
    rows = [('uniform', i, None, b) for i, (_, _, *b) in enumerate(generate(96, 2027010201))]
    assert len({tuple(b) for *_, b in rows} - seen) == len(rows) == 96
    # Keep the old row 18 out of all three aggregate comparisons.
    return rows + old[48:] + [('regression', 18, 111, old[18][-1])]


def check(files, boards, mode):
    results = audit(files, boards, (33, mode))
    for key, r in results.items():
        assert int(r['rss_kib']) < 2 * 1024 * 1024 and float(r['seconds']) <= 5, key
    print("previous row 18", [results[len(boards)-1, m]['length'] for m in (33, mode)])
    for i, (group, number, _, _) in enumerate(boards):
        a, b = results[i, 33], results[i, mode]
        if a['length'] != b['length']:
            print(group, number, a['relative'], a['length'], b['relative'], b['length'])
    return results


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    full = sys.argv[-1] == "--fork"
    if full:
        sys.argv.pop()
    mode = 37 if full else 36
    boards = batch()
    if len(sys.argv) == 1:
        for *_, board in boards:
            print(*board)
    elif sys.argv[1] == '--archive':
        check([ARCHIVE / f"timed{mode}.csv"], boards, mode)
    else:
        folder = Path(sys.argv[1])
        rows = check(sorted(folder.glob("run_*.csv")), boards, mode)
        with open(folder / 'timed.csv', 'w') as stream:
            writer = csv.DictWriter(stream, list(rows[0, 33]), lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows[key] for key in sorted(rows))
