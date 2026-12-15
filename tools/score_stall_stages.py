"""Compare matched solution lengths at each stage after the normal replay checks."""
import csv
from pathlib import Path
import sys

from score_quality import load_rows, read_corpus


def stages(root, cases, mode):
    load_rows(root, mode, cases)
    rows = {}
    for path in root.glob(mode + "_*.csv"):
        with path.open(newline="") as stream:
            for row in csv.DictReader(stream):
                i = int(row["case"])
                seed = int(row["beam_seed"])
                reverse = seed - int(row["reverse_gain"])
                final = int(row["length"])
                if i in rows or row["found"] != "1" or not seed >= reverse >= final >= 0:
                    raise ValueError("invalid stage accounting")
                rows[i] = seed, reverse, final
    return rows


root = Path(sys.argv[1])
out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["suite","stage","cases","wins","ties","losses","net_moves_saved","control_total","candidate_total"])
for suite in ("korf50", "fresh_uniform100"):
    cases, _ = read_corpus(suite+".txt")
    a,b = [stages(root/(suite+"_30s"),cases,m) for m in ("rev8","stall8")]
    for j, stage in enumerate(("beam","reverse","final")):
        delta = [a[i][j]-b[i][j] for i in cases]
        out.writerow([suite,stage,len(delta),sum(d>0 for d in delta),delta.count(0),
                      sum(d<0 for d in delta),sum(delta),sum(r[j] for r in a.values()),sum(r[j] for r in b.values())])
