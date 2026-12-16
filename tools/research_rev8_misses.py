"""Offline audit of real public496 artifacts; no solver/PDB required.
Usage: python tools/research_rev8_misses.py REV8_ARTIFACT.zip SEED5_ARTIFACT.zip
"""
import collections
import csv
import io
import sys
import time
import zipfile

GOAL = bytes(range(25))
D = {"U": -5, "D": 5, "L": -1, "R": 1}
ADJ = [[(j, k) for k, v in D.items()
        if 0 <= (j := i + v) < 25 and abs(i//5-j//5)+abs(i%5-j%5)==1]
       for i in range(25)]

def neighbors(s):
    i = s.index(24)
    a = bytearray(s)
    for j, k in ADJ[i]:
        a[i], a[j] = a[j], a[i]
        yield bytes(a), k
        a[i], a[j] = a[j], a[i]

def replay(s, path):
    out = [s]
    for k in path:
        t = next((t for t, m in neighbors(s) if m == k), None)
        if t is None:
            raise ValueError("illegal move")
        s = t
        out.append(s)
    return out

def load(z, mode):
    rows = {}
    for n in z.namelist():
        if n.startswith("deepcubea496_30s/"+mode+"_") and n.endswith(".csv"):
            for r in csv.DictReader(io.StringIO(z.read(n).decode())):
                i = int(r["case"])
                assert i not in rows
                rows[i] = r
    assert len(rows) == 496
    return rows

def tube(paths, radius):
    # Exact shortest path in the induced subgraph of all vertices within radius
    # of any supplied witness vertex, including all legal edges between them.
    seen = set().union(*paths)
    front = seen.copy()
    for _ in range(radius):
        nxt = {t for s in front for t, _ in neighbors(s) if t not in seen}
        seen.update(nxt)
        front = nxt
    start = paths[0][0]
    q = collections.deque([start])
    parent = {start: (None, "")}
    while q:
        s = q.popleft()
        if s == GOAL:
            break
        for t, k in neighbors(s):
            if t in seen and t not in parent:
                parent[t] = (s, k)
                q.append(t)
    assert GOAL in parent
    p = []
    s = GOAL
    while parent[s][0] is not None:
        s, k = parent[s]
        p.append(k)
    return "".join(reversed(p)), len(seen)

def main():
    with zipfile.ZipFile(sys.argv[1]) as a, zipfile.ZipFile(sys.argv[2]) as b:
        r, w = load(a, "rev8"), load(a, "warm2")
        w2, s5 = load(b, "warm2"), load(b, "seed5")
    models = (r, w, w2, s5)
    paths = {}
    for i, row in r.items():
        opt = int(row["known_optimal"])
        board = bytes(map(int, row["board"].split()))
        assert sorted(board) == list(range(25))
        paths[i] = []
        for model in models:
            x = model[i]
            assert x["board"] == row["board"] and int(x["known_optimal"]) == opt
            p = replay(board, x["path"])
            assert p[-1] == GOAL and len(p)-1 == int(x["length"]) >= opt
            paths[i].append(p)
    miss = [i for i in r if int(r[i]["length"]) > int(r[i]["known_optimal"])]
    print("validated", sum(len(x) for x in paths.values()), "paths; misses", miss)
    for name, model in zip(("warm2", "warm2-repeat", "seed5"), models[1:]):
        wins = [(i, int(r[i]["length"])-int(model[i]["length"]))
                for i in miss if int(model[i]["length"]) < int(r[i]["length"])]
        print(name, "wins", wins)
    rec = [i for i in miss if min(int(m[i]["length"]) for m in models[1:]) ==
           int(r[i]["known_optimal"])]
    print("portfolio recovered", rec, "total saved",
          sum(int(r[i]["length"])-min(int(m[i]["length"]) for m in models) for i in miss))
    for th in (18, 20, 22, 24, 26, 28):
        ids = [i for i, x in r.items() if int(x["beam_seed"]) -
               max(int(x["forward_lower"]), int(x["inverse_lower"])) >= th]
        print("gate", th, "selected", len(ids), "miss", sum(i in miss for i in ids),
              "recover", sum(i in rec for i in ids))
    for rad in range(8):
        for npaths in (1, 2):
            t = time.perf_counter()
            wins = []
            extra = vertices = saved = 0
            for i in miss:
                ps = paths[i][:npaths]
                path, n = tube(ps, rad)
                assert replay(ps[0][0], path)[-1] == GOAL
                old = min(len(p)-1 for p in ps)
                opt = int(r[i]["known_optimal"])
                assert opt <= len(path) <= old
                extra += len(path)-opt
                saved += old-len(path)
                vertices += n
                if len(path)<old:
                    wins.append((i, old, len(path)))
            print("tube", rad, npaths, "wins", wins, "saved", saved, "extra", extra,
                  "vertices", vertices, "seconds", round(time.perf_counter()-t, 3))

if __name__ == "__main__":
    main()
