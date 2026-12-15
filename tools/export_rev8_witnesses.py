"""Export only verified reference-length witnesses from a Rev8 summary artifact."""
import csv
import re
import sys
from pathlib import Path

from score_quality import load_rows, read_corpus

root = Path(sys.argv[1])
cases, _ = read_corpus("deepcubea496.txt")
load_rows(root, "rev8", cases)
for shard in sorted(root.glob("rev8_*.csv")):
    if not re.fullmatch(r"rev8_\d+\.csv", shard.name):
        continue
    with shard.open() as stream:
        for r in csv.DictReader(stream):
            if r["length"] == r["known_optimal"] and int(r["found"]):
                print(r["case"], r["length"], r["board"], r["path"])
