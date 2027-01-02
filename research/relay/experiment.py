"""Replay the opening ablation and the independent timed competition."""
import csv
import sys
from statistics import mean
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ARCHIVE = ROOT / "benchmarks/relay"
sys.path.insert(0, str(ROOT / "research/feedback"))
from feedback_timed import cases
from evaluate import generate, previous_boards, replay, uniform
from timed import audit

PREFIX = ["seed", "back", "forward"]
BRANCHES = ["alternating", "reverse", "reverse_trace", "alt_trace",
            "taper_alt", "taper_rev", "fork_hard", "fork_trace"]


def development():
    old = cases()
    return [old[18]] + old[48:]


def check_probe(path, boards):
    with open(path) as f:
        rows = list(csv.DictReader(f))
    runs = {(int(r["row"]), r["pass"]): r for r in rows}
    ids = range(len(boards))
    assert len(rows) == len(runs)
    assert set(runs) == {(i, tag) for i in ids for tag in PREFIX + BRANCHES}
    results = {tag: [] for tag in PREFIX + BRANCHES}
    for i, (_, _, _, board) in enumerate(boards):
        upper = 181
        for tag in PREFIX + BRANCHES:
            r = runs[i, tag]
            assert int(r["upper"]) == upper and int(r["expanded"]) >= 0
            path = r["path"]
            if path:
                replay(board, path)
                assert len(path) < upper
            n = len(path) if path else upper
            if tag in PREFIX:
                upper = n
            assert n < 181
            results[tag].append(n)
    for joint, first, second in [("fork_hard", "alternating", "reverse"),
                                  ("fork_trace", "alt_trace", "reverse_trace")]:
        for i in ids:
            a, b = (runs[i, k]["path"] for k in (first, second))
            best = min((p for p in (a, b) if p), key=len, default="")
            assert runs[i, joint]["path"] == best
        def nodes(tag):
            return sum(int(runs[i, tag]["expanded"]) for i in ids)
        single = nodes(first) + nodes(second)
        assert nodes(joint) < single
        print(joint, single, "->", nodes(joint), "saved", round(100*(1-nodes(joint)/single), 2), "%")
    with open(ROOT / "benchmarks/feedback/timed.csv") as f:
        old = {int(r["case"]): int(r["relative"]) for r in csv.DictReader(f) if r["mode"] == "35"}
    assert results["alternating"] == [old[i] for i in [18, *range(48, 96)]]
    for tag, lengths in results.items():
        print(tag, "row18", lengths[0], "residual", round(mean(lengths[1:37]), 4),
              "public", round(mean(lengths[37:]), 4),
              "improved over first three", [boards[i][1] for i in ids if lengths[i] < results["forward"][i]])
    return results


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    boards = development()
    if len(sys.argv) == 1:
        for *_, board in boards:
            print(*board)
    else:
        check_probe(ARCHIVE / "probe.csv" if sys.argv[1] == "--archive" else sys.argv[1], boards)
