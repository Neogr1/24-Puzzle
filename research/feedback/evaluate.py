"""Replay independent searches. Pass selection only sees completed solutions."""
import csv
import sys
from pathlib import Path
from statistics import mean

from policy import FORWARD, ALTERNATING, retry, split

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "trajectory"))
from bench import ARCHIVE, data, generate, replay, residual, sign


def previous_boards():
    previous = {tuple(b) for group in data().values() for b in group}
    previous.update(tuple(map(int, line.split()[2:])) for line in
                    (ARCHIVE.parents[1] / 'research/rank/training.txt').read_text().splitlines())
    return previous


def uniform():
    boards = [b for _, _, *b in generate(80, 2027011201)]
    assert len({tuple(b) for b in boards} - previous_boards()) == 80
    return boards


def load(path, boards):
    runs = [{} for _ in boards]
    with open(path) as stream:
        for row in csv.DictReader(stream):
            if row["model"] in ("base", "pair") and path == ARCHIVE / "residual.csv":
                continue
            i = int(row["row"])
            key = row["model"], int(row["schedule"])
            assert 0 <= i < len(boards) and key not in runs[i]
            assert int(row["width"]) == 8192 and 0 < len(row["path"]) < 181
            assert int(row["expanded"]) > 0 and float(row["seconds"]) > 0
            replay(boards[i], row["path"])
            runs[i][key] = row
    for run in runs:
        assert set(run) == {(m, s) for m in ("hard3", "trace") for s in (FORWARD, ALTERNATING)}
    return runs


def fixed(model):
    def run(search):
        return min(search(model, FORWARD), search(model, ALTERNATING), key=len)
    return run


def simulate(policy, run):
    used = []

    def search(model, schedule):
        row = run[model, schedule]
        used.append(row)
        return row["path"]

    path = policy(search)
    assert path in [r["path"] for r in used]
    return len(path), len(used), sum(int(r["expanded"]) for r in used)


def report(runs, ids):
    lengths, counts = {}, {}
    for name, policy in (("trace", fixed("trace")), ("hard3", fixed("hard3")),
                         ("split", split), ("retry", retry)):
        n, calls, nodes = zip(*(simulate(policy, run) for run in runs))
        lengths[name], counts[name] = n, calls
        d = [a - b for a, b in zip(n, lengths["trace"])]
        assert all(x % 2 == 0 for x in d)
        w, l = sum(x < 0 for x in d), sum(x > 0 for x in d)
        print(name, "mean", round(mean(n), 5), "passes", sum(calls), "nodes", sum(nodes),
              "vs trace", w, d.count(0), l, "saved", -sum(d), "p", round(sign(w, l), 5))
    # Under uniform sampling without replacement each board has inclusion
    # probability k/N. This matches the pass count, not the expansion count.
    gains = [max(0, n - len(run["hard3", ALTERNATING]["path"]))
             for n, run in zip(lengths["trace"], runs)]
    retry_counts = counts["retry"]
    k = retry_counts.count(3)
    print("extra passes", k, "random expected savings", k * sum(gains) / len(runs),
          "all retries would save", sum(gains))
    print("id hard3_forward hard3_alt trace_forward trace_alt split retry extra_pass")
    for i, run in enumerate(runs):
        if gains[i] or lengths["split"][i] != lengths["trace"][i]:
            print(ids[i], *(len(run[m, s]["path"]) for m in ("hard3", "trace")
                            for s in (FORWARD, ALTERNATING)),
                  lengths["split"][i], lengths["retry"][i], retry_counts[i] - 2)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    boards = uniform()
    if len(sys.argv) == 1:
        print(len(boards), 0, "hard3,trace")
        for b in boards:
            print(*b)
    else:
        dev = data()["residual"]
        print("development", len(dev))
        report(load(ARCHIVE / "residual.csv", dev), [i for i, *_ in residual()])
        path = ARCHIVE.parent / "feedback/uniform.csv" if sys.argv[1] == "--archive" else sys.argv[1]
        print("uniform", len(boards))
        report(load(path, boards), range(len(boards)))
