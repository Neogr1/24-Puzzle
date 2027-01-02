"""Paired test on all boards where the first four searches of 38 missed."""
import csv
from pathlib import Path
import sys
from public38 import ARCHIVE, public_cases, replay
from verify_consensus import compare, rows


def late_cases():
    cases = public_cases()
    late = []
    for j, r in enumerate(rows(ARCHIVE / 'public38.csv')):
        assert int(r['case']) == j and int(r['mode']) == 38
        if int(r['relative']) > cases[j][1]:
            late.append(cases[j])
    assert len(late) == 27
    return late


def check(files, cases):
    runs = {}
    for path in files:
        for r in rows(path):
            j, m = int(r['case']), int(r['mode'])
            assert 0 <= j < len(cases) and m in (38, 40) and (j, m) not in runs
            i, target, board = cases[j]
            replay(board, r['path'])
            n = len(r['path'])
            assert n == int(r['length']) and int(r['opt']) == -1
            assert 0 < int(r['lower']) <= target <= n <= int(r['relative']) <= int(r['beam'])
            assert (n - target) % 2 == 0 and int(r['passes']) >= 4 and int(r['beam_e']) > 0
            assert 0 < float(r['seconds']) <= 5 and 0 < int(r['rss_kib']) < 2 * 1024**2
            runs[j, m] = r
    assert len(runs) == 2 * len(cases)
    lengths = {k: int(r['length']) for k, r in runs.items()}
    for j, (i, target, _) in enumerate(cases):
        assert all(runs[j, 38][k] == runs[j, 40][k] for k in ('beam', 'relative'))
        if max(lengths[j, m] for m in (38, 40)) > target:
            print(i, 'target', target, '38', lengths[j, 38], '40', lengths[j, 40])
    for m in (38, 40):
        print(m, 'matched', sum(lengths[j, m] == t for j, (_, t, _) in enumerate(cases)),
              'of', len(cases))
    compare(range(len(cases)), 38, 40, lengths)
    print('max seconds', max(float(r['seconds']) for r in runs.values()),
          'peak KiB', max(int(r['rss_kib']) for r in runs.values()))
    return runs


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('assertions required')
    cases = late_cases()
    if len(sys.argv) == 1:
        for _, _, b in cases:
            print(*b)
    elif sys.argv[1] == '--archive':
        check([ARCHIVE / 'wide.csv'], cases)
    else:
        folder = Path(sys.argv[1])
        runs = check(sorted(folder.glob('run_*.csv')), cases)
        with (folder / 'wide.csv').open('w') as stream:
            writer = csv.DictWriter(stream, list(runs[0, 38]), lineterminator='\n')
            writer.writeheader()
            writer.writerows(runs[k] for k in sorted(runs))
