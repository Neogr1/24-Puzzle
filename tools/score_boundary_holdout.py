import csv
import sys

rows = {}
with open(sys.argv[1], newline="") as stream:
    for row in csv.DictReader(stream):
        key = int(row["case"]), int(row["mode"])
        if key in rows:
            raise ValueError("duplicate result")
        rows[key] = int(row["length"]), int(row["expanded"])
if set(rows) != {(i,m) for i in range(1,101) for m in range(4)}:
    raise ValueError("incomplete holdout")
out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["passes","mean_length","mean_expanded","wins","ties","losses"])
for mode, label in enumerate(["diverse","policy","policy_diverse"], 1):
    lengths, diff, work = [], [], []
    for i in range(1, 101):
        seed, base = rows[i,0]
        length, expanded = rows[i,mode]
        lengths.append(min(seed, length))
        diff.append(lengths[-1] - min(seed, rows[i,1][0]))
        work.append(base + expanded)
    out.writerow(["core+"+label, sum(lengths)/100, sum(work)/100,
                  sum(d < 0 for d in diff), diff.count(0), sum(d > 0 for d in diff)])
