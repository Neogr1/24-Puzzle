"""Compare two independent fixed-width passes per board. No wall-time equivalence assumed."""
import csv
import sys


def load(path):
    rows = {}
    with open(path, newline="") as stream:
        for row in csv.DictReader(stream):
            key = int(row["width"]), int(row["case"])
            answer = int(row["solution"])
            reference = int(row["reference"])
            if key in rows or answer < reference or (answer - reference) % 2:
                raise ValueError("duplicate, unsolved or invalid trace")
            rows[key] = reference, answer
    return rows


core, diverse, policy, mixed = map(load, sys.argv[1:])
for rows in (diverse, policy, mixed):
    if core.keys() != rows.keys() or any(core[k][0] != rows[k][0] for k in core):
        raise ValueError("unpaired boards")

out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["width","passes","cases","exact","total_extra","worst","wins","ties","losses"])
for width in sorted({w for w, _ in core}):
    keys = [k for k in core if k[0] == width]
    def extras(second):
        return [min(core[k][1], second[k][1]) - core[k][0] for k in keys]
    baseline = extras(diverse)
    for name, second in [("core+diverse", diverse), ("core+policy", policy), ("core+policy_diverse", mixed)]:
        values = extras(second)
        diff = [v-b for v,b in zip(values, baseline)]
        out.writerow([width, name, len(values), values.count(0), sum(values), max(values),
                      sum(x < 0 for x in diff), diff.count(0), sum(x > 0 for x in diff)])
