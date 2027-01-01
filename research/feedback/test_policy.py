"""Replay known successes and counterexamples without a DB or model training."""
import csv
import unittest

from feedback_timed import cases
from evaluate import ARCHIVE, data, load, replay, residual, simulate, uniform
from policy import retry, split


class PolicyTest(unittest.TestCase):
    def test_retry_uses_only_completed_passes(self):
        for lengths, expected in [([100, 100], 100), ([100, 102], 100),
                                  ([102, 100, 98], 98), ([102, 100, 102], 100)]:
            calls = []

            def search(table, schedule):
                calls.append((table, schedule))
                return 'L' * lengths[len(calls) - 1]

            self.assertEqual(len(retry(search)), expected)
            self.assertEqual(calls, [('trace', 0), ('trace', 2), ('hard3', 2)][:len(lengths)])

    def test_development_recoveries(self):
        runs = load(ARCHIVE / 'residual.csv', data()['residual'])
        by_id = dict(zip((i for i, *_ in residual()), runs, strict=True))
        for i, n in [(10123, 106), (20097, 109)]:
            self.assertEqual(simulate(retry, by_id[i])[:2], (n, 3))
            self.assertEqual(simulate(split, by_id[i])[:2], (n, 2))

    def test_timed_opening_regression(self):
        # Lock in the evidence from this run. Future policies should recover
        # the 111-move upper bound on this development board.
        with (ARCHIVE.parent / 'feedback/timed.csv').open() as stream:
            rows = {int(r['mode']): r for r in csv.DictReader(stream) if int(r['case']) == 18}
        board = cases()[18][-1]
        for mode, best in ((33, 111), (34, 111), (35, 113)):
            row = rows[mode]
            replay(board, row['path'])
            self.assertEqual((int(row['beam']), int(row['relative']), len(row['path'])),
                             (113, best, best))

    def test_unseen_ties_and_regression(self):
        runs = load(ARCHIVE.parent / 'feedback/uniform.csv', uniform())
        for i in [10, 49, 50]:
            n, calls, _ = simulate(retry, runs[i])
            self.assertEqual(calls, 2)
            self.assertEqual(simulate(split, runs[i])[:2], (n - 2, 2))
        self.assertEqual(simulate(split, runs[60])[:2], (108, 2))
        self.assertEqual(simulate(retry, runs[60])[:2], (106, 3))


if __name__ == '__main__':
    unittest.main()
