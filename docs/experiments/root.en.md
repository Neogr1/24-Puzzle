# Large-pattern distance tracking

[Documentation index](../README.md) | [한국어](root.ko.md)

## Initial 12+12 root tracking results

[Run 47673227039](https://github.com/Neogr1/24-Puzzle/actions/runs/47673227039), 320 replay-validated searches. Korf50, 10 s / 5M records.

| Mode | Mean error | P95 error | Exact length | Exact root groups / 100 | Mean root gain | Mean setup s | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 1.993% | **4.35%** | 15/50 | - | - | - | **100.83** |
| Root10 | **1.982%** | 5.83% | **19/50** | 73 | 4.48 | 0.517 | 101.10 |
| Root30 | 2.209% | 5.88% | **19/50** | 81 | 4.80 | 1.148 | 101.37 |
| Alternate10 | 2.360% | 6.25% | 17/50 | 68 | 4.60 | 0.614 | 101.37 |

Depth-12 BFS validation passed (42,272 states, 141,084 edges, 100,000 random move attempts). Root10 exact witnesses were hit 62,487 times across Korf50; setup bounds are meaningful but path-dependent propagation loses strength away from the initial state. The same mean solution length as baseline and worse tail/stress quality do not justify adoption. Retain the Grouped OPEN champion. [CSV](../../benchmarks/root_pattern_summary.csv). The next retained-cache experiment tests whether initialization work can benefit off-path states.

## Completed root-eight and seven-tile base audits

[Root-eight run 47673967331](https://github.com/Neogr1/24-Puzzle/actions/runs/47673967331): all 320 paths valid. Korf50 baseline / cached 12+12 / 8+8+8 / cached 8+8+8 mean errors 1.917 / 1.947 / 1.950 / 2.143%; P95 4.44 / 5.61 / 4.35 / 6.25%; exact-length paths 16 / 18 / 16 / 16 of 50. 8+8+8 solved 149/150 projected root groups with ~0.029 s mean setup, but improved the existing root bound by only 0.08 moves. Cached 12+12 strengthened projected lower bounds 2,047,429 times yet did not improve overall quality. All variants lost on Stress30 mean length. [CSV](../../benchmarks/root_eight_summary.csv).

[Seven-tile audit 47674165048](https://github.com/Neogr1/24-Puzzle/actions/runs/47674165048): 6666 zero-aware / 7665 base / max combination Korf50 mean lower bounds 81.50 / 80.66 / 81.54, uniform100 81.84 / 81.06 / 81.92; incremental 1M moves 0.140677 / 0.103015 / 0.235058 s; process peak RSS 939408 / 6566628 / 7262216 KiB including load. Mixed improves only 1/50 and 4/100 roots. Both audits pass shallow BFS and incremental checks. Do not adopt the weaker base-only 7665; preserve generated archives for future exact blank-component format research. [CSV](../../benchmarks/seven_audit_summary.csv).

## Root tracking with eight-tile groups and retained failure bounds (experimental)

`--root-pattern-pdb 444444` pairs six exact zero-aware four-tile constituents into three eight-tile groups, while the main search continues to use its existing 6666 PDB. No eight-tile archive is built. Generate the small constituents once with `puzzle24 generate --pdb 444444 --zero-aware`. Unused setup time is redistributed across remaining groups. The record holds three uint8 lower bounds without increasing the 32-byte record size. `--root-cache` retains each setup search's bounded direct-mapped TT of completely exhausted thresholds. A matching ordered projection and blank-component membership certify a lower bound of failed threshold + 2 (same distance parity), even when setup timed out. No partial failure or hash-only result can strengthen the bound. This may preserve useful information off the optimal witness path. Cache hit counts and exact group counts are recorded separately. The cache retains up to 65,536 entries per group; memory is included in process RSS, but is separate from the forward record limit.

[Comparison](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-eight.yml): baseline, cached 12+12, 8+8+8, cached 8+8+8, 10% setup of the same ten-second search budget, Korf50 and Stress30 (320 searches). Auxiliary PDB loading excluded from search time, but included in process wall/RSS. No default model change before verification.

## Per-input large-pattern optimum tracking (experimental)

Unlike the per-node interaction probe, the root tracker solves each 12-tile half of the current input using an exact cost-bounded DFS over the joint occupancy graph. The two six-tile zero-aware PDBs are only lower bounds for this initial solve. Only tracked tile moves cost one; complement moves cost zero. The goal requires tracked tiles in place and the blank connected to the goal blank cell. Exhausted parity thresholds certify lower bounds; timeout never claims an optimum. Fully exhausted subproblems are cached with full key and remaining threshold. The small preparation TT is released before forward search. Exact root solution suffixes are stored as per-input witnesses.

During forward search, a packed pair of lower bounds is updated by one moved tile: unchanged group is invariant, the moved group's bound decreases by one (zero becomes one by parity). When the child projection matches an optimal suffix and its blank component, restore its exact remaining cost. This is a path-dependent admissible bound, not an exact derivative of distance; existing state-based PDB and lower-g reopen handling remain. Both group lower bounds are added, then maxed with the existing heuristic. `--root-pattern-percent 10|30 --root-pairing 0|1|2` specifies the share of the *same total search budget* and grouping. If exact setup is too expensive, only its proven lower bounds are used. Benchmark counts exact group solves, root gain, setup time/expansions, witness hits and total solution quality. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-pattern.yml).

Previous local-backup probe: [run 47672139334](https://github.com/Neogr1/24-Puzzle/actions/runs/47672139334), depth 1/2/3 mean gain 0.68/0.72/0.76 Korf50, 0.38/0.58/0.64 OwnUniform100; 5–12 microseconds per root query. [CSV](../../benchmarks/large_pattern_audit.csv). Not applied per node. The root tracking experiment is separate and closer to a per-instance large-pattern solve. 8+8+8 is a follow-up if 12+12 root solves are too expensive.

## Walking Distance result and large-pattern interaction research

[Directional audit run 47671069463](https://github.com/Neogr1/24-Puzzle/actions/runs/47671069463): complete 5x5 Walking Distance table, 65,650,495 states, maximum axis distance 70, 65,650,495 distance bytes, 4,662,360 index bytes. Build 7.411 s, peak RSS 91,396 KiB. Concrete BFS validation passed for 42,272 states, 141,084 edges and 100,000 random move attempts.

| Corpus | Mean LC | Mean WD+directional LC/inversion | Mean current PDB | Combined | Improved over PDB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Korf50 | 78.14 | 79.02 | 81.50 | 81.58 | 2/50 |
| OwnUniform100 | 78.70 | 79.84 | 81.84 | 82.12 | 11/100 |

[CSV](../../benchmarks/walking_audit.csv). WD is useful as a lightweight independent heuristic, but root gains over the current model are small; do not enable it on every node without a selective or incremental evaluator and a paired search benchmark.

A full 12-tile labelled PDB has P(25,12)=2,490,952,020,480,000 rank entries even before blank components. Instead, the new large-pattern interaction probe combines two existing six-tile patterns as an abstract 12-tile problem. The complement's moves are free and the blank's reachable component is collapsed. Starting from the sum of exact six-tile costs, a depth-limited Bellman backup explores each legal unit-cost move of either constituent in the joint occupancy graph. Only the moved tile's constituent rank, occupancy and Manhattan sum need updating; the other exact zero-aware value is invariant. If the base estimate is zero, return zero safely. Three 12+12 pairings of the four existing groups and their transposed views are evaluated; take their maximum, then max with the current heuristic. This is an admissible lower bound, not a fully solved 12-tile table. Larger asymmetric groupings need different constituents and are future candidates.

`large-pattern-audit` compares depths 1/2/3 on Korf50 and OwnUniform100, reporting bound gains, lookup counts and time. `large-pattern-validate` checks exact concrete BFS depths, parity, dominance and consistency including random walks. No additional PDB archives and no default solver changes. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-large-pattern.yml).

## Shared projected lower bounds (experimental)

`--root-live-cache` preserves proven propagated bounds on the ordered large-pattern projection and its exact zero-cost blank component, across different full-board paths and forward workspace restarts. Each group has a bounded 65,536-slot direct-mapped table; collisions discard data, never bypass the full key check. At expansion refresh both projected bounds; at child generation merge the moved group's bound with the shared entry, optional initialization failure cache and exact witness. Cache writes store only admissible bounds, not estimates. This does not raise an existing OPEN record in place: the new bounds affect subsequent children, not the old certificate. Track useful hits, writes, generated children whose bound exceeds the base heuristic, and total gains.

Independent local 3x3 4+4 exact projection BFS oracle (`python3 tools/check_live_root.py`): 5,520 states per group; 160,000 admissibility/parity checks on 80,000 random-walk edges passed; unbounded Python reference cache raised mean propagated sum from 6.7693 to 16.0301, with 74,816 improved steps. This is an invariant/idea check, not a measured 5x5 speed or solution-quality gain. [Paired 5x5 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-live.yml) tests baseline / initialization cache / live cache / both at equal 10 s and 5M forward records, records actual memory overhead and counts.

## Shared projected bounds: measured result

[Run 47675941012](https://github.com/Neogr1/24-Puzzle/actions/runs/47675941012), all 320 paths verified; depth-12 BFS (42,272 states, 141,084 edges, 100,000 random attempts) and independent 3×3 oracle passed.

| Mode | Korf50 mean error | P95 | Exact lengths | Stress30 mean length | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 1.835% | 4.35% | 18/50 | 100.63 | 964.04 |
| Initialization cache | 2.184% | 5.61% | 15/50 | 101.03 | 993.02 |
| Live cache | 2.171% | 5.83% | 17/50 | 101.10 | 993.13 |
| Both | 2.531% | 7.48% | 16/50 | 101.23 | 995.35 |

Live cache had 17,125,145 useful projection-bound hits, but only 180,997/755,771,375 recorded child evaluations (0.024%) raised the existing full-board heuristic. Both caches 298,283/719,847,151 (0.041%). Counts measure this implementation's evaluation events, not unique boards. Initial large-pattern gain +4.48 is real but fails to persist where it matters. Stop this line for now, retain optional code, focus exact labels/learned ordering and stronger zero-aware bounds. No recommended model change. Baseline's lower measured error is another run of the same configuration, not an algorithmic improvement. [CSV](../../benchmarks/root_live_summary.csv).
