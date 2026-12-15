"""Export frozen 30s Own100 teacher paths after coverage, overlap and replay checks."""
import csv
import re
import sys
from pathlib import Path

from score_quality import load_rows, read_corpus

root = Path(sys.argv[1])
cases, _ = read_corpus("own_uniform100.txt")
boards = {b for _, b in cases.values()}
for name in ("korf50", "fresh_uniform100", "deepcubea496"):
    other, _ = read_corpus(name + ".txt")
    if any(b in boards for _, b in other.values()):
        raise ValueError("training board in evaluation set")
rows = load_rows(root, "rev8", cases)
if len(rows) != 100 or not all(r["found"] for r in rows.values()):
    raise ValueError("incomplete teacher")
paths = {}
for shard in root.glob("rev8_*.csv"):
    if re.fullmatch(r"rev8_\d+\.csv", shard.name):
        with shard.open() as stream:
            for row in csv.DictReader(stream):
                paths[int(row["case"])] = row["path"]
for i in sorted(cases):
    print(i, *cases[i][1], paths[i])
