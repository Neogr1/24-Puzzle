"""Compare both archived reference runs and export only failed boards for replay."""
import contextlib
import io
import sys
from paired import ARCHIVE, batch, check


def summarize(boards, pairs, output):
    for name in ("uniform", "residual", "public", "regression"):
        ids = [i for i, case in enumerate(boards) if case[0] == name]
        print(name, len(ids), file=output)
        stable, losses = [], set()
        for i in ids:
            if pairs[36][i, 33]["length"] == pairs[37][i, 33]["length"]:
                stable.append(i)
        print("33 repeated length", len(stable), "of", len(ids), file=output)
        for m, runs in pairs.items():
            delta = {i: int(runs[i, m]["length"]) - int(runs[i, 33]["length"]) for i in ids}
            changes = [delta[i] for i in stable]
            print(m, "on stable rows W/T/L", sum(d < 0 for d in changes), changes.count(0),
                  sum(d > 0 for d in changes), file=output)
            for i, diff in delta.items():
                if diff <= 0:
                    continue
                losses.add(i)
                a, b = runs[i, 33], runs[i, m]
                print("loss", boards[i][1], "candidate", m, "opening", a["relative"], b["relative"],
                      "final", a["length"], b["length"], "passes", a["passes"], b["passes"],
                      file=output)
        for i in sorted(losses):
            yield boards[i][-1]


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    boards = batch()
    with contextlib.redirect_stdout(io.StringIO()):
        pairs = {m: check([ARCHIVE / f"timed{m}.csv"], boards, m) for m in (36, 37)}
    # stdout is suitable for probe.cpp. Never feed task IDs or attainable
    # lengths back to search. These examples are for development only.
    for board in summarize(boards, pairs, sys.stderr):
        print(*board)
