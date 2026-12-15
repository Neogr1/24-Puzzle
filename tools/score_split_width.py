"""Compare independent half-width passes to one full-width pass on matched boards."""
import csv
from statistics import mean
import sys

from score_quality import read_corpus

known, _ = read_corpus("deepcubea496.txt")
unknown, _ = read_corpus("holdout_uniform100.txt")
rows = {}
for path in sys.argv[1:]:
    with open(path, newline="") as stream:
        for row in csv.DictReader(stream):
            ref, i, m = (int(row[k]) for k in ("reference", "case", "mode"))
            corpus = known if ref >= 0 else unknown
            if ref != corpus[i][0] or not 0 <= m <= 4:
                raise ValueError("unexpected reference or mode")
            key = ref >= 0, i, m
            if key in rows:
                raise ValueError("duplicate case")
            rows[key] = tuple(int(row[k]) for k in ("length", "expanded", "peak_records"))

schedules = [("wide",[0]), ("split",[1,2]), ("learned_split",[1,3])]
if any(m == 4 for _,_,m in rows):
    schedules.append(("blend25",[4]))
out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["suite","schedule","cases","mean_length","exact","mean_expanded","peak_records","wins","ties","losses"])
for labeled, count in [(False, 100), (True, 454)]:
    ids = sorted({i for flag,i,_ in rows if flag == labeled})
    if len(ids) != count:
        raise ValueError("missing boards")
    for schedule, modes in schedules:
        lengths, work, peaks, diff = [], [], [], []
        for i in ids:
            passes = [rows[labeled,i,m] for m in modes]
            length = min(r[0] for r in passes)
            lengths.append(length)
            work.append(sum(r[1] for r in passes))
            peaks.append(max(r[2] for r in passes))
            diff.append(length - rows[labeled,i,0][0])
        exact = sum(n == known[i][0] for i,n in zip(ids,lengths)) if labeled else ""
        out.writerow(["selected454" if labeled else "holdout100", schedule, count,
                      round(mean(lengths),5), exact, round(mean(work),2), max(peaks),
                      sum(x<0 for x in diff),diff.count(0),sum(x>0 for x in diff)])
