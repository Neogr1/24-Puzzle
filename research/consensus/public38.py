"""Evaluate one frozen run of 38 or 40 on the 496 public and 50 Korf instances."""
import argparse
import csv
import random
import sys
from contextlib import redirect_stdout
from pathlib import Path
from statistics import mean
from consensus_cases import ARCHIVE, all_inputs, replay


def public_cases(seed=2027010203):
    boards = [(i, k, b) for i, k, *b in all_inputs() if i <= 1050]
    assert {i for i, _, _ in boards} == set(range(1, 497)) | set(range(1001, 1051))
    assert len(boards) == 546
    random.Random(seed).shuffle(boards)
    return boards


def audit(files, boards, partial=False, mode=38):
    runs = {}
    for path in files:
        with path.open() as f:
            for row in csv.DictReader(f):
                j = int(row['case'])
                assert 0 <= j < len(boards) and j not in runs
                i, target, board = boards[j]
                assert int(row['mode']) == mode and int(row['opt']) == -1
                replay(board, row['path'])
                n = len(row['path'])
                assert n == int(row['length']) and 0 < int(row['lower']) <= target <= n
                assert (n - target) % 2 == 0 and n <= int(row['relative']) <= int(row['beam'])
                assert int(row['beam_e']) > 0 and int(row['passes']) > 0
                assert float(row['seconds']) > 0 and int(row['rss_kib']) > 0
                runs[j] = row
    assert partial or len(runs) == len(boards)
    for suite, lo, hi in [('public', 1, 496), ('Korf', 1001, 1050)]:
        ids = [j for j in runs if lo <= boards[j][0] <= hi]
        if not ids:
            continue
        diff = {boards[j][0]: int(runs[j]['length']) - boards[j][1] for j in ids}
        secs = [float(runs[j]['seconds']) for j in ids]
        print(suite, 'matched after seed and opening',
              *(sum(int(runs[j][field]) == boards[j][1] for j in ids)
                for field in ('beam', 'relative')))
        print(suite, 'matched', sum(x == 0 for x in diff.values()), '/', len(ids),
              'extra', sum(diff.values()), 'missed', sorted((i, n) for i, n in diff.items() if n),
              'average seconds', round(mean(secs), 4), 'max', max(secs),
              'late', sum(t > 5 for t in secs), 'peak KiB', max(int(runs[j]['rss_kib']) for j in ids))
    return runs


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('assertions required')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', choices=(38, 40), type=int, default=38)
    action = parser.add_mutually_exclusive_group()
    action.add_argument('--archive', action='store_true', help='replay the archived run')
    action.add_argument('--misses', action='store_true', help='write missed boards to stdout')
    parser.add_argument('path', nargs='?', type=Path, help='worker directory or retry log with --archive')
    args = parser.parse_args()
    if args.path and (args.misses or (args.archive and args.mode != 38)):
        parser.error('retry logs require --archive with mode 38')
    cases = public_cases(2027010203 if args.mode == 38 else 2027010204)
    filename = f'public{args.mode}.csv'
    if args.archive or args.misses:
        with redirect_stdout(sys.stderr if args.misses else sys.stdout):
            runs = audit([ARCHIVE / filename], cases, mode=args.mode)
        missed = [('retry', i, k, b) for j, (i, k, b) in enumerate(cases)
                  if int(runs[j]['length']) > k]
        if args.misses:
            for _, _, _, board in missed:
                print(*board)
        elif args.path:
            from verify_consensus import check_passes
            check_passes(args.path, missed, (38, 39))
    elif args.path:
        results = audit(sorted(args.path.glob('run_*.csv')), cases, mode=args.mode)
        with (args.path / filename).open('w') as stream:
            writer = csv.DictWriter(stream, list(results[0]), lineterminator='\n')
            writer.writeheader()
            writer.writerows(results[i] for i in sorted(results))
    else:
        for _, _, board in cases:
            print(*board)
