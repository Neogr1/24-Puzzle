"""Check every path and report the policy and scoring changes separately."""
import csv
import sys
from pathlib import Path
from statistics import mean
from consensus_cases import ARCHIVE, diagnostics, paired_cases, replay, screening, sign

MODES = (33, 37, 38, 39)


def rows(path):
    with open(path) as stream:
        yield from csv.DictReader(stream)


def check_passes(path, cases=None, modes=(33, 37)):
    if cases is None:
        cases = diagnostics()
    logs = {(i, m): [] for i in range(len(cases)) for m in modes}
    for r in rows(path):
        logs[int(r['row']), int(r['arm'])].append(r)
    for (i, m), log in logs.items():
        upper = 181
        improvements = []
        assert log
        for j, r in enumerate(log, 1):
            assert int(r['pass']) == j and int(r['upper']) == upper
            assert int(r['expanded']) >= 0
            if r['improvement']:
                replay(cases[i][-1], r['improvement'])
                n = len(r['improvement'])
                assert 0 < n < upper
                if j > 1:
                    assert (upper - n) % 2 == 0
                upper = n
                improvements.append((j, n))
        assert improvements and improvements[0][0] == 1
        if cases[i][-2] is not None:
            assert upper >= cases[i][-2]
        print(cases[i][1], m, 'pass, length', improvements, 'of', len(log))
    print('completed passes', sum(map(len, logs.values())))


def compare(keys, baseline, candidate, lengths):
    diff = [lengths[i, candidate] - lengths[i, baseline] for i in keys]
    assert all(d % 2 == 0 for d in diff)
    w, l = sum(d < 0 for d in diff), sum(d > 0 for d in diff)
    print(candidate, 'vs', baseline, 'W/T/L', w, diff.count(0), l, 'saved', -sum(diff),
          'p', round(sign(w, l), 6))


def check_screen(path):
    cases, runs = screening(), {}
    for r in rows(path):
        i, m = int(r['row']), int(r['model'])
        assert 0 <= i < len(cases) and (i, m) not in runs
        assert 0 < len(r['path']) < 181 and int(r['expanded']) > 0 and float(r['seconds']) > 0
        replay(cases[i][-1], r['path'])
        runs[i, m] = r
    assert set(runs) == {(i, m) for i in range(len(cases)) for m in range(4)}
    lengths = {key: len(r['path']) for key, r in runs.items()}
    for group, ids in [('dev', range(8)), ('residual', range(8, 44)), ('pilot', range(44, 91))]:
        print(group, len(ids))
        for m in range(4):
            print(m, 'mean', round(mean(lengths[i, m] for i in ids), 5),
                  'seconds', round(mean(float(runs[i, m]['seconds']) for i in ids), 5))
            if m >= 2:
                compare(ids, 1, m, lengths)


def check_timed(files):
    cases, runs = paired_cases(), {}
    for file in files:
        for r in rows(file):
            i, m = int(r['case']), int(r['mode'])
            assert 0 <= i < len(cases) and m in MODES and (i, m) not in runs
            group, _, target, board = cases[i]
            n = len(r['path'])
            assert int(r['opt']) == -1 and int(r['length']) == n
            assert 0 < int(r['lower']) <= n <= int(r['relative']) <= int(r['beam']) < 181
            assert int(r['beam_e']) > 0 and int(r['passes']) >= 1
            assert 0 < float(r['seconds']) <= 5 and 0 < int(r['rss_kib']) < 2 * 1024**2
            if group == 'public':
                assert int(r['lower']) <= target <= n
            if target is not None:
                assert (target - n) % 2 == 0
            replay(board, r['path'])
            runs[i, m] = r
    assert len(runs) == len(MODES) * len(cases)
    print('replayed', len(runs), 'max seconds', max(float(r['seconds']) for r in runs.values()),
          'peak KiB', max(int(r['rss_kib']) for r in runs.values()))
    lengths = {k: len(r['path']) for k, r in runs.items()}
    openings = {k: int(r['relative']) for k, r in runs.items()}
    for group in ('uniform', 'residual', 'public', 'guard', 'regression'):
        ids = [i for i, case in enumerate(cases) if case[0] == group]
        print(group, len(ids))
        for m in MODES:
            avg = lambda name: round(mean(float(runs[i, m][name]) for i in ids), 5)
            print(m, 'opening', avg('relative'), 'mean', avg('length'), 'sec', avg('seconds'),
                  'passes', avg('passes'))
            if group in ('residual', 'public'):
                print('at or below reference', sum(lengths[i, m] <= cases[i][2] for i in ids))
        print('opening comparisons')
        for a, b in ((37, 38), (38, 39)):
            compare(ids, a, b, openings)
        print('final comparisons')
        for a, b in ((33, 37), (33, 38), (33, 39), (37, 38), (38, 39)):
            compare(ids, a, b, lengths)
        for a, b in ((37, 38), (38, 39)):
            changed = sum(runs[i, a]['path'] != runs[i, b]['path'] for i in ids
                          if lengths[i, a] == lengths[i, b])
            print('same length, distinct path', a, b, changed)
        for i in ids:
            if len({lengths[i, m] for m in MODES}) > 1 or group in ('guard', 'regression'):
                print('case', cases[i][1], *[lengths[i, m] for m in MODES])
    return runs


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('assertions required')
    if len(sys.argv) == 1:
        check_passes(ARCHIVE / 'passes.csv')
        check_screen(ARCHIVE / 'probe.csv')
        check_timed([ARCHIVE / 'timed.csv'])
    else:
        folder = Path(sys.argv[1])
        check_passes(folder / 'passes.csv')
        check_screen(folder / 'probe.csv')
        results = check_timed(sorted((folder / 'timed').glob('run_*.csv')))
        with (folder / 'timed.csv').open('w') as stream:
            writer = csv.DictWriter(stream, list(results[0, 33]), lineterminator='\n')
            writer.writeheader()
            writer.writerows(results[k] for k in sorted(results))
