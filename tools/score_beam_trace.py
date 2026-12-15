"""Summarize independent single-pass traces, with paired length changes."""
import csv
import statistics
import sys

def load(path):
    data = {}
    with open(path, newline="") as stream:
        for raw in csv.DictReader(stream):
            row = {k: int(v) for k, v in raw.items()}
            key = row["width"], row["case"]
            if key in data:
                raise ValueError("duplicate trace")
            data[key] = row
    return data

base = load(sys.argv[1])
for path in sys.argv[1:]:
    data = load(path)
    if data.keys() != base.keys() or any(r["reference"] != base[k]["reference"] for k, r in data.items()):
        raise ValueError("unpaired traces")
    for width in sorted({w for w, _ in data}):
        rows = [r for (w, _), r in data.items() if w == width]
        lost = [r for r in rows if r["first_drop"]]
        def quality(r):
            return r["solution"] if r["solution"] >= 0 else float("inf")
        pairs = [(quality(r), quality(base[width, r["case"]])) for r in rows]
        print(path, width, "cases", len(rows), "drops", len(lost),
              "median", statistics.median(r["first_drop"] for r in lost) if lost else None,
              "by30", sum(r["first_drop"] <= 30 for r in lost),
              "tie", sum(r["h_minus_cutoff"] == 0 for r in lost),
              "plus2", sum(r["h_minus_cutoff"] == 2 for r in lost),
              "alternate", sum(r["solution"] == r["reference"] for r in lost),
              "exact", sum(r["solution"] == r["reference"] for r in rows),
              "wtl", sum(a < b for a,b in pairs), sum(a == b for a,b in pairs), sum(a > b for a,b in pairs))
