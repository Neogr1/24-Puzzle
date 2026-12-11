# Solver architecture and validation

[Documentation index](../README.md) | [한국어](solver.ko.md)

## Search
- Manhattan + LIS-based linear conflict; additive PDB partitions; maximum across partitions and diagonal symmetry.
- 125-bit packed board, hash-based duplicate detection, g-value reopening.
- Anytime weighted A* schedule 4, 2.5, 1.7, 1.3, 1.1, 1. Default: restart at each weight. `--reuse` preserves OPEN and best-g between weights, rebuilding the weighted heap; reaching the record cap triggers a restart at the next weight with the incumbent and lower bound retained.
- Separate unweighted f queue for lower-bound certificates; prune only against incumbent with admissible h.
- --weight 1 requests A*; --ida selects memory-bounded IDA* (weighted if requested).
- --weight 2 --first selects one first-solution pass.
- --focal K chooses from up to K eligible low-f nodes; --model PATH optionally ranks candidates with a learned score. This is a small K-Focal-inspired variant, not a reproduction of the published algorithm or batched GPU inference.
- Search may return no solution before limits; optimal=1 indicates a certificate according to this implementation. The validation command checks exact distances from an independent reverse BFS.
- PDB generator collapses zero-cost connected blank regions, stores minimum distance across blank positions, and uses dense partial-permutation ranking.
- Compression chooses smallest gzip representation among raw, absolute or exact (PDB-MD)/2 residual, byte, minimum-width or bit-plane layouts. Restored values are exact. XZ/Zstd and 1-bit zero-aware PDB are future improvements, not implemented here.

## Learned heuristic (experimental)
```sh
./build/puzzle24 dataset --count 1000 --steps 30 --seconds 1 --nodes 100000 > train.csv
python tools/train.py train.csv model.txt
./build/puzzle24 bench --pdb 55554 --focal 16 --model model.txt --weight 1.2 --count 3 --steps 40
```
The dataset labels only paths certified optimal; each suffix is also optimal. The shallow CPU MLP uses tile displacement features, is not admissible and only changes search ordering. An exploratory local training run obtained 3.57 moves MAE on a same-distribution validation split; not a test of uniform boards. No trained MLP model file is bundled; retrain using the script. Frozen small linear residual-ordering coefficients are included separately in the C++ research code. A DeepCubeA-style large-scale value network and true batched learned search are not finished.

## Adaptive weight controller

`--adaptive` starts at weight 2.2. Before finding a solution, stalls increase the weight. Once an incumbent U exists, the controller uses the certified gap U/L−1 and elapsed time fraction to set a target weight, then smooths the change. OPEN and best-g are preserved when possible; capacity-limited restarts retain U and L and try nearby weights. The controller continues until the time budget or a proof, rather than stopping after six passes. Reference optimal lengths are never passed to the solver.

## Experimental search optimizations

| Flag | Function |
| --- | --- |
| `--compact` | Open-addressed best-g index with record IDs, replacing the node-based hash map |
| `--packed-pdb` | Direct three-bit MD residual lookup, with raw-byte fallback for out-of-range groups |
| `--refine` | Reserve up to 15% of the search budget for bounded path-window shortening |
| `--opportunistic-refine` | Up to 35 ms of path refinement after each new incumbent; continue global search |

The compact/refinement flags require `--adaptive`. The packed PDB option also works for other search modes. All options are opt-in.

```sh
./build/puzzle24 bench --pdb 6666 --corpus benchmarks/korf50.txt --count 50 --seconds 10 --nodes 3000000 --adaptive --compact --packed-pdb
```

## Validation and comparisons

```sh
./build/puzzle24 validate --pdb 444444,55554 --steps 14 --count 4
./build/puzzle24 heuristic-bench --pdb 6666 --count 1000000
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --restart
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --reuse
```

The independent BFS validator checks admissibility, incremental updates and exact path lengths for sampled A*, IDA* and reuse searches. The 6666 CI run covered 42,272 states and 141,084 directed moves through depth 12. The local incremental validation through depth 14 covered 218,893 states and 728,278 moves. Initial reuse validation passed through depth 12 with 444444 and 55554.

Incremental evaluation updates only affected rows, columns, and PDB groups. Use `--full-heuristic` to compare against full recomputation.

[Earlier benchmarks](../../benchmarks/summary.csv) · [Development roadmap](../../ROADMAP.md)

## Current research CLI (2026-12-11)

| Option | Purpose |
| --- | --- |
| `--component-zero` | Exact component-ranked zero-aware lookup; mutually exclusive with direct lookup |
| `--reserve-records --packed-records` | Reserve storage and use 24-byte records |
| `--packed-index 2` | Dense exact-key index |
| `--packed-reclaim-percent 20 --packed-reclaim-single-pass` | Ranked reclamation, single-pass rebuild |
| `--post-weight 1.4 --post-weight-until 2` | Warm2: fixed post-incumbent weight until two seconds from search start, then adaptive |
| `--branch-stats` | Record completed forward expansions and mutually exclusive branching counters |

These flags have compatibility constraints; use the exact [5 s reference command](../../README.md#current-models-2026-12-11). The web API exposes these flags through validated packed presets. Learned Beam remains an ordering-only candidate available through `puzzle24_beam` and the web experimental presets. See [beam research](../research/layer-beam.md), [search experiments](../experiments/search.en.md), and [current roadmap](../../ROADMAP.md).

[Algorithm internals / 알고리즘 상세](../algorithms/README.md)
