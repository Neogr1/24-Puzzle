"""Run the two fixed policies and direction split on identical boards."""
import csv
import sys
from pathlib import Path

from evaluate import ARCHIVE, generate, previous_boards, uniform
from timed import audit, inputs

MODES = (33, 34, 35)


def cases():
    previous = inputs()
    seen = previous_boards() | {tuple(b) for b in uniform()}
    rows = [('uniform', i, None, b) for i, (_, _, *b) in enumerate(generate(48, 2027011202))]
    assert len({tuple(b) for *_, b in rows} - seen) == 48
    rows.extend(row for row in previous if row[0] != 'uniform')
    assert len(rows) == 96
    return rows


def compare(files, boards):
    runs = audit(files, boards, MODES)
    print("Final differences. Each column shows seed/opening/final/pass count.")
    print("group id", *MODES)
    for i, (group, key, _, _) in enumerate(boards):
        # Both experimental arms use trace for the first forward pass.
        assert runs[i, 34]['beam'] == runs[i, 35]['beam']
        if len({runs[i, m]['length'] for m in MODES}) > 1:
            print(group, key, *('/'.join(runs[i, m][k] for k in
                  ('beam', 'relative', 'length', 'passes')) for m in MODES))
    return runs


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('assertions required')
    boards = cases()
    if len(sys.argv) == 1:
        for *_, board in boards:
            print(*board)
    elif sys.argv[1] == '--archive':
        compare([ARCHIVE.parent / 'feedback/timed.csv'], boards)
    else:
        folder = Path(sys.argv[1])
        rows = compare(sorted(folder.glob('run_*.csv')), boards)
        with open(folder / 'timed.csv', 'w') as stream:
            writer = csv.DictWriter(stream, list(rows[0, 33]), lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows[k] for k in sorted(rows))
