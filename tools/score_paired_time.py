#!/usr/bin/env python3
"""Compare paired length outcomes at elapsed checkpoints and at return."""
import argparse
import csv
import math
import re
import statistics
import sys
from pathlib import Path

CHECKPOINTS = ((.1, '100ms'), (.5, '500ms'), (1, '1s'), (2, '2s'),
               (5, '5s'), (10, '10s'), (20, '20s'), (30, '30s'))


def load(root, mode, count):
    rows = {}
    for p in sorted(root.glob('*.csv')):
        if not re.fullmatch(re.escape(mode) + r'_\d+\.csv', p.name):
            continue
        with p.open(newline='') as f:
            for r in csv.DictReader(f):
                k = int(r['case'])
                if k in rows:
                    raise ValueError(f'{mode}: duplicate case {k}')
                rows[k] = r
    if len(rows) != count:
        raise ValueError(f'{mode}: expected {count}, got {len(rows)}')
    return rows


def identity(r):
    return tuple(map(int, r['board'].split())), int(r['known_optimal'])


def length(r, field):
    v = int(r[field])
    d = int(r['known_optimal'])
    if v < -1 or (v >= 0 and d >= 0 and v < d):
        raise ValueError('invalid length or reference')
    if field == 'length' and (v >= 0) != (r['found'] == '1'):
        raise ValueError('invalid solved flag')
    return None if v == -1 else v


def sign_p(w, l):
    # Exact two-sided sign test, conditional on non-tied pairs.
    n = w + l
    return min(1.0, 2 * sum(math.comb(n, i) for i in range(min(w, l) + 1)) / (2 ** n))


def summarize(base, other, keys, field, mode, scope, time):
    a = [length(base[k], field) for k in keys]
    b = [length(other[k], field) for k in keys]
    d = [identity(base[k])[1] for k in keys]
    w = sum(y is not None and (x is None or y < x) for x, y in zip(a, b))
    l = sum(x is not None and (y is None or x < y) for x, y in zip(a, b))
    delta = [y-x for x, y in zip(a, b) if x is not None and y is not None]
    known = all(x >= 0 for x in d)
    return dict(mode=mode, scope=scope, time=time, cases=len(keys),
                baseline_solved=sum(x is not None for x in a),
                candidate_solved=sum(x is not None for x in b),
                baseline_exact=sum(x == z for x, z in zip(a, d)) if known else '',
                candidate_exact=sum(x == z for x, z in zip(b, d)) if known else '',
                wins=w, ties=len(keys)-w-l, losses=l, both_solved=len(delta),
                mean_delta=statistics.mean(delta) if delta else '',
                worst_regression=max(0, max(delta)) if delta else '',
                sign_p=sign_p(w, l))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('root', type=Path)
    p.add_argument('--count', type=int, required=True)
    p.add_argument('--budget', type=float, required=True)
    p.add_argument('--baseline', default='baseline')
    p.add_argument('--modes', nargs='+', required=True)
    a = p.parse_args()
    if not math.isfinite(a.budget) or a.budget <= 0 or a.count <= 0:
        p.error('positive finite budget and count required')
    base = load(a.root, a.baseline, a.count)
    keys = sorted(base)
    scopes = [('all', keys)]
    if all(identity(base[k])[1] >= 0 for k in keys):
        for lo, hi in ((0, 80), (81, 90), (91, 100), (101, 1000)):
            group = [k for k in keys if lo <= identity(base[k])[1] <= hi]
            if group:
                scopes.append((f'{lo}-{hi}', group))
    results = []
    for mode in a.modes:
        other = load(a.root, mode, a.count)
        if other.keys() != base.keys() or any(identity(base[k]) != identity(other[k]) for k in keys):
            raise ValueError(f'{mode}: paired inputs or references differ')
        for scope, group in scopes:
            for t, suffix in CHECKPOINTS:
                if t <= a.budget:
                    results.append(summarize(base, other, group, 'best_at_'+suffix, mode, scope, str(t)))
            results.append(summarize(base, other, group, 'length', mode, scope, 'return'))
    writer = csv.DictWriter(sys.stdout, fieldnames=results[0].keys())
    writer.writeheader()
    writer.writerows(results)


if __name__ == '__main__':
    main()
