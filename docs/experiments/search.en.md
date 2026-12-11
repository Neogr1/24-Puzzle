# Search and data-structure experiments

[Documentation index](../README.md) | [한국어](search.ko.md)

## Incumbent-bounded DFS results

[Run 47670024057](https://github.com/Neogr1/24-Puzzle/actions/runs/47670024057), 320 replay-validated searches (Korf50 and Stress30, 10 s / 5M records).

| Mode | Mean error | P95 error | Exact length | Mean expansions | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | **1.915%** | **4.44%** | **17/50** | 8,696,538 | **100.57** |
| Polish25 | 2.059% | 5.50% | 16/50 | 13,700,523 | 101.17 |
| Polish50 | 3.135% | 7.62% | 11/50 | 18,763,487 | 101.97 |
| Ascending50 | 3.042% | 7.62% | 12/50 | 18,912,756 | 102.17 |

All configurations solved every board. Despite more expansions, bounded DFS produced worse path quality and only 0/1/1 improvements to incumbents across Korf50 in the three polish variants. Ascending50 certified three optimal solutions versus one in the baseline, not enough to justify adoption. Keep Grouped OPEN as the recommendation. [CSV](../../benchmarks/polish_summary.csv).

## Incumbent-bounded DFS polish (experimental)

`--polish-percent 25|50` reserves the corresponding fraction of the same total wall budget once an incumbent exists, releases the weighted workspace, and explores the admissible bound U-2 with an incrementally updated PDB, low-h child ordering and bounded full-key transposition cache. Cache entries include incoming move and remaining budget; only exhausted subtrees are recorded. No cache hit from an unfinished search is used to prune. Exhausting a bound certifies the next parity-compatible lower bound. `--polish-ascending` instead starts at the certified lower bound. If the first solution arrives late, the unused reserved phase can shrink or disappear. Both policies preserve valid incumbent on timeout. [Paired Korf50/Stress30 experiment](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-polish.yml).


## Frontier retention results

[Run 47665479559](https://github.com/Neogr1/24-Puzzle/actions/runs/47665479559), all 320 paths replay-validated. Korf50, 10 s / 5M records.

| Mode | Mean error | P95 | Mean expansions | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: |
| Grouped baseline | 1.993% | 4.35% | 8,326,330 | 965.86 |
| Fingerprint | 1.955% | 4.44% | 8,795,228 | 963.70 |
| Reclaim | 2.118% | 5.50% | 7,843,360 | 979.91 |
| Combined | 2.116% | 5.71% | 8,860,647 | 979.75 |

Reclaim reduced restarts from 122 to 61 but did not improve path quality. Fingerprint is promising but the earlier grouped 1.910% record remains the recommendation. [CSV](../../benchmarks/reclaim_summary.csv).

## Target-directed reverse frontier (experimental)

`--reverse-percent 10` or `--reverse-percent 20` reserves a fraction of the single-thread wall-clock budget and record cap for a reverse weighted search from the goal toward the input, using target-specific Manhattan and LIS line conflict. Forward PDB search uses the remaining budget and record capacity and joins exact full-state matches to stored feasible suffixes. A match does not prove the suffix optimal and never closes the forward node solely because a match was found. The ordinary forward admissible lower bound is preserved. This is an asymmetric two-phase bidirectional pilot, not simultaneous MM/NBS or an exact bidirectional algorithm. [Paired 240-search benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reverse.yml) records meetings, reverse nodes/time and total quality. Counterbalanced mode order, CPU affinity, equal total record/time budgets.

The full quality-v2 baseline workflow was corrected to compute shard offsets before counts (Bash local assignment evaluation); the original incomplete run is not a valid result.

## Frontier retention and fingerprint index (experimental)

`--reclaim-open` retains all improving live OPEN records and their immutable ancestor chains at the record cap, forgetting only unneeded duplicate-table entries. A compaction must recover at least 20% of records or the original restart is used. Rebuild best-g, grouped OPEN and lower buckets; preserve the incumbent and certified lower bound. `--fingerprint-index` stores a 9-bit hash tag in the unused upper bits of a 32-bit slot and still verifies full key equality on tag matches. It is limited to compact indices with <=8,388,607 records. Compare each option and their combination at 5M/10 s on Korf50 and Stress30, with RSS, restart and reclaimed-record counters. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim.yml).


## Hybrid search (Korf50)

[Run 47656385821](https://github.com/Neogr1/24-Puzzle/actions/runs/47656385821), 250 replay-validated solutions, 10 s per board.

| Configuration | Mean error | P95 | Exact length | Mean search time |
| --- | ---: | ---: | ---: | ---: |
| Portfolio single 5M (repeat) | 2.69% | 6.67% | 14/50 | 9.940 s |
| Stitch | 2.65% | 6.67% | 14/50 | 9.936 s |
| Perimeter | 2.61% | 6.67% | 14/50 | 9.936 s |
| Hybrid single | 2.65% | 6.67% | 14/50 | 9.938 s |
| Hybrid dual 3M | **2.60%** | **6.25%** | 13/50 | 9.944 s |

[CSV](../../benchmarks/hybrid_summary.csv). Best historical mean remains 2.26% (portfolio single 5M); the repeat was 2.69%. The model picker ranks measured Korf50 runs by mean error, then P95 and time, and shows repeat results separately. The recommended model is selected even when its PDB needs preparation; Quick Start selects a ready smaller profile. No automatic large download or generation is performed.

## Packed state and lower-bound buckets (Korf50)

[Run 47657714952](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952): 200 replay-validated paths, single 6666 Zero-Aware Direct + Lazy, packed PDB, adaptive portfolio, 5M records, 10 s per board.

| Configuration | Solved | Mean error | P95 | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 50/50 | 2.87% | 7.48% | 13/50 | 9.921 s | 5,176,774 |
| Fast State | 50/50 | 2.49% | 6.25% | 14/50 | 9.913 s | 5,930,451 |
| Lower Buckets | 50/50 | 2.68% | 7.34% | 13/50 | 9.892 s | 5,615,408 |
| Combined | 50/50 | **2.26%** | **6.25%** | **15/50** | **9.879 s** | **6,427,337** |

Combined expands 24.2% more nodes than the paired baseline. Depth-14 validation passed: 218,893 states, 728,278 directed moves, and 100,000 random move attempts. The 2% mean / 5% P95 target remains open. [Summary CSV](../../benchmarks/fast_state_summary.csv) · [Raw artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952/artifacts/15991690067).

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --fast-state --bucket-lower --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Potential search results

[Run 47660554991](https://github.com/Neogr1/24-Puzzle/actions/runs/47660554991): 320 successful searches, all paths checked, 10 s / 5M records.

| Mode | Korf50 mean | Korf50 P95 | Korf50 exact length | Stress30 mean length | Stress30 mean certified gap upper bound |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline (Fast All) | **2.11%** | **5.94%** | **15/50** | **100.83** | 11.44% |
| Potential | 4.92% | 10.31% | 9/50 | 104.23 | 14.98% |
| Mixed | 2.92% | 7.21% | 12/50 | 101.77 | 11.22% |
| Mixed + restart | 2.70% | 6.19% | 13/50 | 101.63 | **11.09%** |

Baseline remains the recommended strategy. The stress set has unknown optima. [Korf CSV](../../benchmarks/potential_summary.csv) · [Stress CSV](../../benchmarks/stress30_summary.csv).

## Grouped weighted OPEN (experimental)

`--grouped-open` stores one weighted-heap item per nonempty (g,h) bucket, with record IDs kept in insertion order and popped newest-first. Reweighting rebuilds the bucket heap rather than scanning all records. The weighted score and tie-break order remain unchanged; the independent admissible lower-bound accounting is unchanged. Potential ordering is not supported by this option. The original heap remains the default.

[Paired benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-grouped-open.yml) compares ordinary and grouped OPEN at 5M and 8M record limits, on Korf50 and the fixed Stress30 set at 10 s. Tests compare queue order against the ordinary heap, fixed-budget workspace traces, and independent BFS distances. Memory and speed improvements are hypotheses until measured.

## Incumbent-relative potential search (experimental)

After the initial weighted search finds an incumbent of length U, `--potential` ranks OPEN by h/(U−2−g), with out-of-target states ranked last. The target reflects the fixed solution-length parity of a sliding puzzle. The admissible lower-bound queue, reopen rules and path validation are unchanged. `--potential-mix` alternates potential and weighted ordering in response to a lack of improvements; `--stall-restart` permits a restart after three stalled control intervals if sufficient time remains. These are optional policies, evaluated against the latest combined baseline.

[Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-potential.yml): paired Korf50 plus 30 deterministic uniform solvable boards (seed 20261206), 10 s / 5M records per board. The generated stress set has no reference optimal lengths: report solution lengths, certified error upper bounds and excess over the best observed feasible solution, not actual optimality error.

## Packed state and lower-bound buckets (experimental)

`--fast-state` updates the packed key by XOR of two tile fields, caches the blank position, and reuses the state heuristic on reopen. `--bucket-lower` replaces the admissible lower-bound heap with exact integer f counts, maintaining counts on expansion and supersession. The weighted priority queue remains unchanged. Both options are available in advanced web settings. [Comparison workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-state.yml).


## Portfolio and record budget (Korf50)

[Run 47654744973](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973), all 300 searches completed and all 300 paths independently replayed in the summary job. Single-threaded, 10 s per board.

| Configuration | Mean error | P95 error | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block dual, 3M | 2.91% | 7.55% | 10/50 | 9.967 s | 4,680,806 |
| Direct + lazy dual, 3M | 2.78% | 6.25% | 10/50 | 9.952 s | 5,408,848 |
| Portfolio dual, 3M | 2.58% | **5.94%** | 12/50 | 9.941 s | 5,297,508 |
| Direct + lazy dual, 5M | 2.46% | 6.25% | 13/50 | 9.949 s | 5,244,396 |
| Portfolio dual, 5M | 2.72% | 7.34% | 13/50 | 9.963 s | 5,083,710 |
| Portfolio single, 5M | **2.26%** | 6.25% | **15/50** | **9.926 s** | 6,082,856 |

All configurations solved 50/50. The single-partition portfolio has the best mean error; the dual 3M portfolio has the best P95. [Summary CSV](../../benchmarks/portfolio_summary.csv) · [Raw result artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973/artifacts/15990197622).

Best mean-error configuration:

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Perimeter and incumbent stitching (experimental)

`--perimeter 10` builds an exact reverse-BFS table around the goal within the search budget. A forward search record that reaches this perimeter can immediately append its exact suffix. `--stitch` scans incumbent checkpoints against already discovered best-g records at control intervals; it replaces a prefix only when the resulting complete path is shorter and replay-valid. Both are optional and require adaptive search. The web UI exposes their combination with the portfolio strategy.

[Paired Korf50 benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-hybrid.yml) compares the single 5M portfolio baseline, each optimization separately, their combination, and a dual 3M hybrid. DeepCubeA396 remains untouched for final evaluation.


## Direct index / lazy evaluation (Korf50 and DeepCubeA100)

[Run 47652196596](https://github.com/Neogr1/24-Puzzle/actions/runs/47652196596), 750 searches; all solved. 10 s, 3M records. Each suite is reported separately.

| Configuration | Korf50 mean | Korf50 P95 | Korf50 expansions | DeepCubeA100 mean | DeepCubeA100 P95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block, dual | **2.77%** | 7.34% | 4,133,707 | 1.13% | 4.40% |
| Direct, dual | 2.84% | **7.08%** | 4,453,126 | 1.15% | 4.44% |
| Lazy, dual | 2.97% | **7.08%** | 4,627,113 | 1.11% | 4.40% |
| Direct + Lazy, dual | 2.89% | 7.34% | 4,816,389 | 1.09% | 4.40% |
| Direct + Lazy, single | 3.00% | 7.55% | 5,954,140 | **1.03%** | **4.26%** |

Combined expands 16.5% more nodes on Korf50 than block, without a corresponding mean-error improvement. Direct/lazy remains optional. Full metrics: [CSV](../../benchmarks/direct_zero_summary.csv). The depth-12 validator passed in both suites.

## Adaptive portfolio (experimental)

`--portfolio --adaptive` rotates legal-move expansion order across workspaces and selects weight biases using observed incumbent improvements and lower-bound gains, with exploration of untried biases. No reference optimum is used. At the same 10 s budget, the next Korf50 benchmark isolates the portfolio effect and increases the retained record limit from 3M to 5M. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio.yml).


## Direct zero-aware lookup and lazy partitions

Local microbenchmark using the actual six-tile group `0_1_2_5_6_7` (artifact 15987406168), 3M uniform rank/blank queries, identical checksums.

| Metric | Block index | Direct index |
| --- | ---: | ---: |
| Lookup time | 0.139130 s | 0.096459 s |
| Index storage (logical array bytes) | 190,973,532 | 120,371,260 |

Of 20,349,395 distinct ranks with overrides, most have one component override (21,630,269 total records). The direct index uses bitmap rank, one 32-bit inline value for singletons, and a separate payload for multiple components or high distances. Distance parity is checked when constructing the index. The local test checked every recorded component and 3M additional queries. These are group-level lookup results, not whole-solver measurements.

`--zero-direct` enables the direct index, using the existing archive. `--lazy-partitions` skips exact zero-aware sums whose parent value plus one cannot exceed the child's current lower bound. Both preserve the original maximum heuristic; the lazy option applies to A* child evaluation, not DFS updates. [Paired Korf50 / DeepCubeA100 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-direct-zero.yml).

```sh
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Full optimization ablation

[Run 47547374794](https://github.com/Neogr1/24-Puzzle/actions/runs/47547374794), all 50 Korf boards. The table was recovered from the ten successful shard artifacts; the original summary job failed. Each case has a 10 s search budget; 1.5M records except the 3M variant.

| Mode | Mean actual error | P95 | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Adaptive | 4.47% | 9.52% | 6/50 | 10.064 s | 4,812,079 |
| Compact | 3.60% | **7.48%** | 7/50 | 10.005 s | 6,508,927 |
| Compact + packed | 3.72% | 7.62% | 7/50 | 10.006 s | 6,066,385 |
| Compact + packed (3M) | **3.46%** | 7.69% | **12/50** | 10.007 s | 5,869,285 |
| Compact + opportunistic refinement | 3.52% | 7.62% | 7/50 | 10.003 s | 7,236,412 |

All modes solved 50/50. [Summary CSV](../../benchmarks/optimization_full_summary.csv). The next target is mean actual error ≤2%, P95 ≤5%, around 10 s per board. These are measured against reference optima, not estimated from lower bounds. The target has not yet been reached.

## Optimization ablation (local diagnostic pilot)

Korf cases 1, 8, 27; selected difficult inputs, not a representative sample. 10 s, 1.5M records unless otherwise noted.

| Mode | Mean actual error | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: |
| Adaptive | 8.59% | 10.115 s | 4,201,146 |
| Compact index | **6.74%** | 10.002 s | 5,886,116 |
| Reserved path refinement | 10.61% | 8.660 s | 3,564,144 |
| Compact + reserved refinement | 10.64% | 8.509 s | 4,925,660 |
| Compact + packed PDB | **6.74%** | 10.002 s | 5,651,006 |
| Compact + packed 6666/55554 | 7.97% | 10.004 s | 4,186,793 |
| Compact + opportunistic refinement | 7.97% | 10.003 s | 6,656,540 |
| Compact + packed PDB (3M records) | **2.75%** | 10.003 s | 5,215,938 |

[Measurements](../../benchmarks/optimization_pilot.csv). Packed PDB reduces 6666 table storage in RAM from 510.05 MB to 191.27 MB (excluding search and loader buffers); the original compressed files remain unchanged. Reserved path refinement was slower in quality terms and can leave time unused. The 3M-record configuration achieved lengths 99, 108, and 103 for reference optima 95, 108, and 99. It is the strongest candidate in this diagnostic pilot; confirm on the full corpus before changing defaults.

[Full ablation workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-optimizations.yml)

## Anytime workspace reuse

GitHub Actions [run 47542921916](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916), 6666, 10 paired uniform boards, 10 s / 1.5M records.

| Metric | Restart | Reuse |
| --- | ---: | ---: |
| Solved | 10/10 | 10/10 |
| Mean length | 109.00 | 109.20 |
| Mean lower bound | 91.00 | 90.80 |
| Mean gap upper bound | 18.56% | 19.00% |
| Mean search time | 4.075 s | 3.502 s |
| Mean expansions | 1,749,281 | 1,482,613 |

[Experiment artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916/artifacts/15941944100)

## Portfolio epoch restart pilot (2026-12-08)

Test whether the 8M 5s gain / 10s regression relates to coupling of arm/weight/move-order changes to record capacity. Opt-in --portfolio-epoch-ms 2500 restarts from root after incumbent exists, 2500ms since last solution or certified-lower improvement (or workspace creation), at a control deadline, with remaining time≥control interval and epoch/2. Preserve incumbent/lower; reuse capped arm switch; separate epoch_restarts CSV; incompatible with other restart/refinement modes. Correctness relies on existing restart invariant; integration pending. Local C++20 GCC14.2 -O3 -Wall -Wextra -Werror AMD EPYC 9V74 Linux6.18.64, 1,939,248 policy combinations and sequence with two restarts pass (0.00s, 1536KiB, exit0), /mnt/data/epoch-rd/test.log. Not full search validation. Initial compile failed misleading-indentation warning, fixed line break. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio-epoch.yml): direct5M, gated5/6/7/8M, gated8M+epoch, 5/10s Korf50 and Stress30, 960 searches, paired boards/budgets and counterbalanced order, RSS/P95/restarts/replay. Default unchanged; fresh seed and repeated release tests before adoption.

## Completed epoch/capacity paired (2026-12-08)

[Run 47943155081](https://github.com/Neogr1/24-Puzzle/actions/runs/47943155081), commit 4121d3b8, artifact 16116299641 SHA256 verified bba5478e0bdc2d423ecc3efa5161a6ac8ec13d114f5c33de560beeeddd379888. Independent Python replay 960/960, paired IDs/boards/references/bounds checked. [CSV](../../benchmarks/portfolio_epoch_paired_summary.csv). Single pinned CPU per shard; environment and raw latency/metrics in artifact. 5s Korf50 baseline/gated5/6/7/8M/epoch8M mean extra 3.40/3.28/3.12/2.60/2.44/2.52, 8M W/T/L 18/32/0. 10s 2.04/2.00/2.12/2.28/2.52/2.12. 10s epoch improves over gated8M by 0.40 moves, restarts 65→77 with 24 voluntary, worst8→6, but mean worse than baseline. 10s Stress30 epoch mean length100.70 vs baseline100.7667, unknown optima. Keep 5s 8M candidate, defer general adoption; under new quality-first protocol decide with 30s paired run 47944662139. Default unchanged.

## Completed 30s portfolio paired / independent cohort (2026-12-08)

[Run 47944662139](https://github.com/Neogr1/24-Puzzle/actions/runs/47944662139), artifact 16118527011 SHA256 verified 45eac9954c2fe62a132a2d33e469ab91dcf4d78aecaa4b6348e4917a72d416dc. Independent replay320/320 and paired IDs/boards/references/bounds checks. Korf50 30s baseline/gated5m/gated8m/epoch8m mean extra1.80/1.76/1.60/1.76, exact19/19/23/20, worst6 all, RSS965.398/689.078/721.215/721.887MiB. Gated8m W/T/L6/42/2, restarts426→253. Stress30 mean length100.50/100.50/100.433/100.567, gated8m W/T/L2/27/1, unknown optima. [CSV](../../benchmarks/portfolio_30s_paired_summary.csv). Keep recommendation unchanged before repeated independent evaluation. One pinned CPU per shard; raw environment in artifact.

[New independent paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fresh-30s.yml): seed0x24D0812, uniform40 and MD≥86 conditional uniform40 (hard proxy, unknown exact distances), frozen manifest/SHA before search, exclude public/OwnUniform/own-exact labels and roots, 160 paired searches at 30s base5M vs gated8M. Separate from tuned Korf50, never use for training. Local fixture excludes647 prior evaluation boards/goal, two identical generations, uniform MD mean77.45/high MD89.65, 377 high-MD draws; CI additionally excludes own-exact. Results pending, independent of learned ranking.

## Completed independent 30s paired (2026-12-08)

Run 47951044442, artifact 16119773862 SHA-256 79664f881da15579011f8caab4fef52f32e573456fe7239e377b4abcaecae629; 160/160 replay, paired IDs/boards/references/bounds checked. 30s uniform40 baseline→gated8m mean length105.25→104.70, W/T/L10/29/1, gap upper10.630→9.579%, RSS966.844→699.492MiB. High-MD40 mean117.80→116.70, W/T/L15/25/0, gap upper13.018→11.657%, RSS965.918→721.297MiB, restarts361→213. Unknown optima.
High MD is a difficulty proxy. [CSV](../../benchmarks/fresh_30s_paired_summary.csv). Freeze gated8M as evaluation candidate, preserve champion/default. [Full 646-search evaluation](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-gated8m-quality-30s.yml) same DeepCubeA496/Korf50/OwnUniform100, 30s; separate hosts, not controlled paired baseline. No tuning on fixed evaluation inputs. Decide after exact lengths, tails, RSS and replay.

## 30-second capacity expansion comparison (2026-12-08)

Gated8M peak RSS approximately 723MiB; test 12M/16M record limits within 2GiB resource target to preserve search generations. [240-search paired pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-capacity-30s.yml), Gated8/12/16M, Korf50/Stress30 30s, counterbalanced order, same PDB/portfolio, no fingerprint index. RSS unverified until measurements; reject above 2GiB or weaker tail. Default unchanged.

## Capacity and branching metrics (2026-12-08)

Run 47987621365 artifact16137132212 SHA256 db5f09d49f288b4bbb689e41f06e4651dfb5960467a33c2082dc4e0f00d957b8, independently verified, replay240/240, paired IDs/boards/references/bounds. Korf50 8/12/16M exact23/24/25, mean extra1.56/1.36/1.36, worst6/4/4, W/T/L12M6/41/3,16M5/43/2, restarts242/151/102, RSS721.754/1016.203/1030.062MiB. Stress30 mean100.30/100.1667/100.1667, both2/28/0, unknown optima.
[CSV](../../benchmarks/capacity_30s_summary.csv). Freeze 16M as evaluation candidate. [Full paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-capacity-full-branch-30s.yml) 8M/16M 30s on identical DeepCubeA496/Korf50/OwnUniform100, 1292 searches, 20 counterbalanced shards, both --branch-stats. Preserve 8M recommendation and ongoing fast fusion run47990367080.

New --branch-stats counts legal degree, inverse, duplicate, bound cuts, fresh/better-g enqueue per completed forward expansion, split before/after first incumbent. Excludes root insertion, stale pops, auxiliary search; includes repeated expansions across restarts. Weighted aggregates, accounting identity checks, historical rows null. Uniform-blank theoretical degree3.2, nonroot noninverse2.2, not measured search averages. Local C++20 GCC -O3 -Wall -Wextra -Werror: 25 degrees and 911 possible classifications, incomplete classification detected, wall0.00s RSS1536KiB. Full integration and overhead pending; no retrospective estimates. [Protocol](../../benchmarks/PROTOCOL_V2.md).

## Large record reservation (2026-12-08)

Record size32B; compact index power-of-two slots >=cap*1.5+1, 4B/slot. 16M/20M index128MiB, 24M index256MiB. Existing vector grows geometrically from 1M; crossing16M allocates32M capacity and transiently coexists with old array. Opt-in --reserve-records reserves exact cap for adaptive compact, no reclaim, <=24M. Default unchanged. New generation reserve; actual RSS depends on page touch and allocator. Separate estimates from measurements.

Local GCC C++20 -O3 -Wall -Wextra -Werror single process, 32B synthetic record fill six runs: 16M peak501600→501504KiB, 20M1001444→626560, 24M1001440→751616, matching checksums; 24M fill+checksum0.568243→0.224581s. One run per mode, excludes PDB/OPEN/index, not solver speed. [CSV](../../benchmarks/record_reserve_micro.csv), [code](../../tests/record_reserve_pilot.cpp), local /mnt/data/capacity-reserve-rd. [400 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-capacity-reserve-30s.yml): baseline16M/reserved16M/20M/24M/reserved16M+lazy fusion, Korf50+Stress30, 30s, all branch stats, five counterbalanced shards. Isolate reservation at same cap and fusion at reserved16M. Require measured RSS<=2GiB and quality/coverage/replay before adoption; no hard runtime memory limit, RSS gate after measurement. Separate profiling overhead audit still pending.

## 24-byte exact search records (2026-12-08)

32-byte original record contains 128-bit storage for 125-bit board key (hi bits61..63 unused), uint32 parent/g, uint16 h, move/open/blank, 3-byte optional root tracker. New exact 24-byte layout: key retains all 125 board bits, high three unused bits hold low blank bits; meta64 parent25 (all ones maps to UINT32_MAX root), g25 (immutable predecessor chain g<=record ID), h9, move2 (root decoded255), open1, high blank2. No probabilistic key, canonical key() masks all metadata before hash/equality/unpack/moved_key. h<=511, g/parent/blank checked, no silent truncation. Packed layout rejects root tracker and lazy dual plus other incompatible experiments. Opt-in --packed-records --reserve-records, <=32M. h overflow fails explicitly, not fallback. Templated workspace preserves uncompressed layout and avoids per-access runtime dispatch. Nonadaptive/reuse path retains full layout. Existing user defaults unchanged. New packed24M and packed32M are evaluation candidates only.

Local C++20 GCC -O3 -Wall -Wextra -Werror, 2M field roundtrip/mutation comparisons, nine rejected invalid inputs, 0 failures, wall0.03s RSS1664KiB. Six single-process synthetic reserved-array fills with complete readback/mutation/checksum, 16/24/32M, peak RSS 501504→376576,751616→564096,1001600→751616KiB. No PDB/OPEN/index included, not full solver latency. [CSV](../../benchmarks/record24_micro.csv), [test](../../tests/record24_test.cpp). Local /mnt/data/record24-rd. 24B records save 8 bytes per record (244.14MiB at32M), index 256MiB at32M; measured whole solver RSS pending. [Paired workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-record24-30s.yml) reserved full16M/full24M/packed24M/packed32M, 320 searches Korf50+Stress30, all branch stats, 30s counterbalanced; same-cap comparison separates representation from capacity. Actual workspace deterministic LC test across 128 random walks, compare statuses/path/lower/expansion/branch counters and capacity stops under fixed weights without deadline. Full integration pending CI; old 400-search run48014881772 preserved. No hard memory limit; reject candidates exceeding 2GiB RSS.

## Completed reserve and packed record comparisons (2026-12-08)

Run48014881772 artifact16148739950 SHA256 557fe3c366eaa23f04b204b95b2ac1f91bf15b94c2acfd2840f40dbfa0c6383c; run48019469034 artifact16150703830 SHA256 e8a95646e57476a2b3f941142e559a5634764356948701be677ceeff0cb879d6. Both verified locally, 720/720 independent replay, paired case/board/ref, lower<=ref<=path (known), proof flags and branching accounting. Reserve experiment Korf50 baseline/res16/res20/res24/lazy16 exact28/27/25/26/27, extra1.24/1.24/1.36/1.28/1.16, worst4 all, RSS1027.547/1021.559/1154.512/1417.355/1018.789MiB, Stress30 lengths100.033/100.033/100.30/100.50/100.033. Packed experiment Korf50 baseline reserved16/full24/packed24/packed32 exact25/27/27/28, extra1.36/1.16/1.20/1.16, worst4 all, restarts103/60/61/43, RSS1022.949/1418.762/1235.449/1431.344MiB, enqueued/exp1.83553/1.79819/1.79692/1.77277. Stress30 length100.10/100.433/100.233/100.033 (unknown optima). Packed workspace LC deterministic 128 boards,272 comparisons,230453 expansions,99 solved,59 capacity stops passed. [Reserve CSV](../../benchmarks/reserve_capacity_30s_summary.csv), [Packed CSV](../../benchmarks/record24_30s_summary.csv). Packed32M frozen candidate, [full 1292 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-packed32-full-30s.yml) original unreserved16M vs reserved packed32M, 646 boards each, 30s, same branch profiling, 20 shards; comparison of total configurations, not pure representation. No default change. Public corpus evaluation is not independent generalization.

## 25-bit ID / 7-bit fingerprint index

Packed records limit32M leaves seven high bits in a uint32 slot; none=UINT32_MAX cannot collide because ID<32000000<2^25-1. Always compare exact canonical board key on tag match; collision only costs probes, no false pruning. Mode1 same power-of-two slots, mode2 cap+cap/2+1 slots, home=floor(uint32(hash)*n/2^32), linear wrap. High seven tag bits independent of low32 home bits under uniform hash. At32M mode2 48,000,001 slots vs67,108,864, 183.105 vs256MiB, 72.895MiB saved (index only); higher load ~2/3 vs .477. Opt-in --packed-index 1|2 requires packed records, 64-bit, exact keys, old modes preserved. Local C++20 GCC -O3 -Wall -Wextra -Werror, 2M synthetic keys, 2M inserts +2M hits +2M misses per mode, equal checksum, forced identical hash and wrap/sentinel pass. Baseline/tagged/dense full key checks6458479/2035136/2093170, probes10458479/10458479/18010782, insertion0.106379/0.108553/0.146683s, lookup0.344397/0.238194/0.333950s. Total wall1.30s peak RSS57200KiB across sequential modes (not individual). Synthetic timings single process, not real solver speed. [CSV](../../benchmarks/packed_index_micro.csv). Actual workspace test extended to compare all modes on same search states, [240 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-packed-index-30s.yml), baseline/tagged/dense packed32M, 30s, Korf50+Stress30, branch profiling. Integration pending. No hard runtime RSS limit; reject over2GiB.

## Completed packed index and rank-based frontier recovery (2026-12-08)

[Run48029154770](https://github.com/Neogr1/24-Puzzle/actions/runs/48029154770), artifact16155576208 SHA256 c81a25170b7284aeceac57254ef52cb9390bc9b511285be704b93a82dd04133f, independently checked; 240/240 replay and branch accounting passed. Korf50 baseline/tagged/dense exact28 all, extra1.12 all, W/T/L0/50/0, mean expansions22476047/23927520/23847604, RSS1433.164/1435.168/1360.602MiB. Stress30 all paths equal length per case, mean100.033, unknown optima. LC workspace test128 boards/272 comparisons/230453 expansions/99 solved/59 capacity stops passed for all representations/index modes. CI 2M synthetic lookup0.225559/0.183049/0.266226s. [CSV](../../benchmarks/packed_index_30s_summary.csv). Dense is resource-efficient follow-up candidate, not a quality promotion; official packed32M without index remains. More expansions alone does not prove better paths.

New packed rank reclamation preserves every live record with g+h<U plus its immutable ancestor chain. Reverse pass marks bits; forward prefix popcount maps old ID to new exactly; compact in place, release old grouped OPEN before rebuilding exact best-g/OPEN/lower buckets, preserve ID order. Forgotten closed entries can cause extra expansion, not loss of improving frontier. Old reclaim at 5M/10s had weaker quality; this is a new test at32M, not an assumed improvement. At32M remap bytes128000000→6000004 (95.31% reduction for temporary remap only). Local GCC C++20 -O3 -Wall -Wextra -Werror: synthetic 32M predecessor DAG, full mark comparison and 5664807 retained rank/parent comparisons, zero mismatches; mark+seal0.128512s, total wall0.95s RSS288640KiB (includes reference map and synthetic arrays). [CSV](../../benchmarks/rank_keep_micro.csv). Source/tests and existing mapping equivalence CI pending. Opt-in --packed-reclaim-percent 20|40 at capacity after incumbent with >3s remaining, read-only marking can abort before commit; atomic rebuild can overrun deadline (measure P95/maximum, do not claim hard real-time). Minimum free fraction, otherwise restart. New counters reclaim_attempts/reclaim_seconds, existing reclaims/reclaimed. [240 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-packed-reclaim-30s.yml) dense32M control vs ranked20/40, Korf50/Stress30, all branch stats, same 30s. No default change; measured RSS/quality gate before adoption. No direct local full-solver integration test; CI test compares old map vs new rank on 256 LC walks including successful reclaim and abort.

## Grouped potential ordering (2026-12-08)

Previous per-record potential ordering at 5M/10s was rejected. Revisit only with packed32M and grouped OPEN, because every record in a (g,h) bucket shares the same priority. After the first incumbent U, set B=U-2 (fixed path parity), priority=h/(B-g) when g+h<=B, zero for eligible goals, infinity otherwise. Preserve independent admissible lower, pruning, reopen and incumbent. Grouped tie policy (score,h,g,descending ID) remains, so infinite-score or goal ties can differ from old per-record (score,h,descending ID); no claim of identical old search ordering. Grouped reweight touches buckets, not records. Weighted mode unchanged. --grouped-potential 1 always after incumbent; 2 uses existing two-control-interval alternating stagnation rule; initial first-solution search unchanged; packed portfolio only, no reclaim. Counter potential_intervals/potential_expanded records exposure. No tuning on DeepCubeA496. Local C++20 GCC14.2 -O3 -Wall -Wextra -Werror Intel Xeon Platinum8573C: synthetic queue 40000 exact pop matches against independent (f,h,g,id) oracle over80 mixed reweight/push/pop stages, 1M nodes/20800 buckets/40 reweights compare full heap construction0.805693s vs grouped0.0117478s, same top each time, wall0.91s RSS45392KiB. Local copy of GroupedOpen with sampled_tie stub (unused in these tests); actual repository CMake test runs real header, not yet completed. Micro excludes PDB, search, insertion/pop timing and old heap stale filtering; no whole-solver speed claim. [CSV](../../benchmarks/grouped_potential_micro.csv), [test](../../tests/grouped_potential_test.cpp). [240 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-grouped-potential-30s.yml) dense32M baseline vs always/mix, same Korf50/Stress30 30s and branch profile, workspace LC 128 boards full-vs-packed/dense under switching, replay/branch/lower and capacity. Existing ranked reclaim run48048355578 still running at commit; preserve it. No default or recommendation change. 

## Reclaim and grouped potential completed (2026-12-08)

Reclaim run48048355578 artifact16164790132 SHA256 6a70ec4bd9cb9002b867156a55512e5fee3e057b9cbb7b5761039abd29042477; potential run48051765560 artifact16165488935 SHA256 2aaf09c50658d6b3af4f102c635982feb7788d3366fee64b32d9002e5ce5ca1c. Both independently checked; 480/480 replay, matched board/ID/reference, certificate/lower/length, branch accounting and expansions equal. [CSV](../../benchmarks/reclaim_potential_30s_summary.csv). Reclaim Korf50 baseline/20/40 exact27/30/29, mean extra1.16/0.92/1.08, worst4 all, restart44/10/20, enqueued/exp1.76498/1.72275/1.73657, RSS1356.938/1371.160/1362.496MiB, W/T/L6/44/0 and2/48/0. Reclaim20 46 attempts/41 successful, 578718694 reclaimed records across50 searches, total79.342895s reclaim cost, mean1.587s per input, max30.080295s vs baseline30.060495; both 46/50 above strict30s. Stress30 mean length100.10/99.9667/99.9667, unknown optimum, both W/T/L2/28/0. Workspace256 boards/647 comparisons/40 successful reclaims/112 aborts/200 solved passed. Actual grouped potential baseline/always/mix exact28/19/26, mean extra1.12/3.04/1.24, worst4/10/4, enqueued/exp1.76648/2.00975/1.97898, bound prune18.77/5.46/7.03%; Stress30 mean100.033/102.50/100.433. Reject potential and mix for quality. Grouped queue micro CI40 reweights0.939078→0.0114083s, workspace128 boards264 comparisons passed. These are separate paired runs, no cross-run latency claim.

Freeze Dense32M+Reclaim20 candidate: [1938 searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim-full-30s.yml) current original packed32M, dense32M and dense32M+reclaim20, each646 boards, same30s and branch stats, 20 counterbalanced shards. Separate effects of index and reclaim. No strict real-time guarantee, report overrun separately, preserve recommendation until full validation. Existing default unchanged. No tuning on individual DeepCubeA496 cases.

## OPEN cache pilot and explicit resource metrics (2026-12-08)

Independent experimental copy of GroupedOpen uses stable unordered_map value pointers for top/pop/prefer, with exact same heap ordering and sampled tie; no solver integration. Local GCC C++20 -O3 -Wall -Wextra -Werror, seed241209, 2000008 mixed operations, 890439 pop comparisons, 8 full clears, exact matching state checks and checksum489062343416. Six alternating repeats, median baseline0.3795265s vs cached0.375147s (1.154% reduction); two repeats favored baseline. Wall5.34s RSS67156KiB for entire experiment including operation tape and both queues. Pointer added to both pilot layouts; this does not compare to the exact old memory layout. First exploratory pass without releasing map bucket capacity yielded larger apparent improvement; full-release repeated pilot is the reported result. Defer integration; preserve [pilot source](../../tests/pilots/cached_open_pilot.cpp) and [raw CSV](../../benchmarks/cached_open_micro.csv). Build g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/pilots/cached_open_pilot.cpp -o /tmp/cached_open_pilot.

Benchmark diagnostics: strict deadline, historical +250ms tolerance, max overrun, weighted expansions/s, full resource coverage, 30s Phase A quality and resource gates separately. Local Python 12 unit tests passed before additional partial-resource check, CI pending. Recompute original paired run48029154659 DeepCubeA496: gated16M strict351/496, packed32M315/496, both >250ms zero, max overrun .157509/.097140s. This corrects interpretation of '30s' as a target rather than exact hard runtime limit. [Branch profiling overhead pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-branch-overhead-30s.yml) packed32M same cap off/on, 100 searches on full Korf50, max-parallel2 to limit runner competition; no result yet. Existing full reclaim run48058337885 and hard cohort48058337887 not cancelled. Official recommendation unchanged.

## Branch profiling overhead completed (2026-12-08)

Run48064565779 artifact16173485039 SHA256 eeca0497b9c4ec8f722244860f47116bad0e36d94cc7b413b503711ee4ceb9f8 verified. Independent replay100/100 and on-mode branch identity. Korf50 packed32M off/on exact28/28, extra1.12/1.12, W/T/L0/50/0, expansions/s848217.44/850883.28, mean seconds28.663534/28.636864, peak RSS1430.422/1430.965MiB, both 44 restarts, 46 strict overruns and zero >250ms. No observed throughput penalty in this one paired run, +0.31% may be noise, not evidence of intrinsic acceleration. Retain profiling in research comparisons. [CSV](../../benchmarks/branch_overhead_30s_summary.csv).

## Single-pass ranked reclaim rebuild (2026-12-09)

Rechecked original full reclaim artifact16171175429: DeepCubeA496 reclaim20 attempted269, succeeded219, freed2,939,855,898 total records, total432.374712s; Korf50 attempts47/success42; OwnUniform100 attempts97/success82. Failed attempts include deadline and minimum-free rejection; no per-attempt failure reason recorded, so cannot attribute all to threshold. Existing two-pass rebuild reconstructs best-g slots, then scans records and performs exact lookup for every live OPEN. In compact mode each live record is already the unique best-g version; a lower-g replacement closes the old record. Stable ascending new ID order preserves per-bucket LIFO. Single-pass rebuild inserts index and live OPEN/counts in one scan after compaction, checks live supersession/nonbest errors explicitly, leaves old path/mark/deadline logic unchanged. Opt-in --packed-reclaim-single-pass requires packed ranked reclaim. Default unchanged.

Local synthetic C++20 -O3 -Wall -Wextra -Werror, 6,000,000 24-byte mock records, 4M distinct keys with 2M better-g replacements and 1,334,860 live records. Compare full slot arrays, OPEN insertion order and f counts exactly; four alternating timed repeats, checksums13928389592344323678 all equal. Old/new probes9,758,501/7,887,902; median0.4152535/0.317297s, 23.59% time reduction. Whole micro wall4.09s peak RSS263340KiB, includes both tables and data. Mock hashes and OPEN vector only, not actual GroupedOpen heap, not full reclaim or solver speed. [Raw CSV](../../benchmarks/reclaim_rebuild_micro.csv), [pilot](../../tests/pilots/reclaim_rebuild_pilot.cpp). Actual packed workspace test compares two-pass vs single-pass with deterministic LC, replay/lower/branch counters and abort behavior. [240 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim-rebuild-30s.yml) existing reclaim20 vs single20 and single10 on Korf50/Stress30, same dense32M, 30s and branch stats. Threshold10 is a fixed exploratory candidate to test more frequent reuse, may worsen cost; no adaptive threshold claim. Actual solver build, correctness, latency and quality pending. Preserve existing hard rank run48092738284 and official research recommendation. No hard deadline guarantee.

## Retired CLOSED prefix cache (2026-12-09)

Successful rank reclaim preserves all live improving OPEN and their ancestors, but forgets other closed prefixes. Cache exact canonical Key and its old g for discarded non-OPEN records only. A closed prefix has already been expanded, safely bound-pruned, completed, or superseded by a better-g path. All still-improving frontier witnesses remain; bounds only tighten and immediate inverse leads back to a shorter prefix. Consequently a new arrival at the same state with g>=cached g is dominated within the same workspace. If a cache entry is evicted by collision, only duplicate suppression is lost. Never reuse this cache across a full restart or cache an unexpanded improving OPEN record. Cache update only after the read-only mark/threshold/deadline checks succeed. Probe only on primary index miss after successful reclaim; exact key comparison, no fingerprint-only pruning. Count cached duplicate as ordinary duplicate in branch accounting, with separate retired_hits/writes/replacements. Opt-in --retired-g-bits 20|22, 24/96MiB on 64-bit 24B entries; plain packed ranked reclaim only, no rank experiments. Runtime defaults unchanged. Integration proof relies on complete expansion at capacity boundary and invariant that retained improving frontier is complete; no change to lower-bound function. Verify exact shallow roots separately.

Local GCC C++20 -O3 -Wall -Wextra -Werror exact-key synthetic test: 2M remember operations, 4M additional queries plus 2M immediate post-insert reads, 992096 sampled hits, 1300904 changed entries, 957149 collision replacements, 65536 slots/1572864 bytes, zero false hits or invented smaller g values. Elapsed0.301985s, total wall0.30s peakRSS10704KiB including oracle map. [CSV](../../benchmarks/retired_g_micro.csv). This validates cache mechanics, not solver soundness or speed. Actual workspace CI test uses 320 walks, independent MD-pruned exact DFS on 64 walks of length12..24, remaining 256 harder walks replay/counter/abort checks, exact bound and exhaustion checks when oracle known. [240 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-retired-g-30s.yml) current two-pass Reclaim20 vs same plus cache20/22, Korf50/Stress30, branch stats, 30s. Measure quality, memory and actual hits, not assume improvement. Single-pass trial48098441229 remains separate. No integration result yet.

## Completed reclaim rebuild and retired cache pilots; rearm on reclaim (2026-12-09)

Run48098441229 artifact16188245430 SHA256 eefa117f4a8cae180576042dd57498c6a15dc4f3a93f29035e0c35e71a82376f; run48099919495 artifact16188141661 SHA256 556ab6f888c7931e38607b2b0a0375dc9c3f8555195913da271559de25eb7c91. Both downloaded and independently verified SHA256 and all 480 path replays, matched input/reference IDs, lower/upper and certificate consistency, branch identities and total expansion equality. [CSV](../../benchmarks/reclaim_retired_30s_summary.csv). Single-pass Korf50 baseline/single20/single10 exact31 each, mean extra.92/.88/.92, worst4 all, total reclaim seconds76.033221/58.310123/68.320414, reclaims37/38/43, attempts42/43/47, restarts17/14/16, W/T/L single20 1/49/0, single10 0/50/0. Stress30 all lengths equal per board. Workspace equivalence PASS256 boards/647 checks/40 successful reclaims/112 aborts. Single20 total reclaim cost reduction23.31% includes attempts (not isolated per-success cost). Freeze single20 for [1292 full paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-single-reclaim-full-30s.yml) vs original two-pass reclaim20, all 646 boards each, 30s, branch stats, same cap/index. No promotion before full validation.

Retired cache Korf50 baseline/cache20/cache22 exact30 each, extra.92/.96/.96, W/T/L0/49/1 for both. Cache20/22 hits301852/492296, writes455091988/432237705, total reclaim cost78.818207→93.69184/97.630123s. Stress30 all equal lengths. Workspace PASS320 boards, 64 independent exact oracles, 749 calls, 233 solved, 160 certified, 49 reclaims, 119 hits, 55937 writes, 122 aborts. Reject for quality/cost; retain opt-in code. No claim of global proof from shallow tests.

Current portfolio UCB arm selection runs on full restart, not successful reclaim; fewer restarts can reduce strategy changes. New opt-in --reclaim-reweight uses the same six-arm scores and existing target/bias formula but also switches immediately after successful reclaim, retaining OPEN and incumbent. No changes to admissible bound, pruning, capacity or initial search. No claim of UCB optimality (rewards are per control interval, variable duration). Existing selection factored into portfolio_arm.hpp; local GCC C++20 -O3 -Wall -Wextra -Werror PASS100010 tests (100k fixed-seed randomized states vs old inline selection, eight trigger combinations, two empty-arm tie cases). Not a full-solver test. Counter reclaim_arm_switches counts switches on successful reclaim only. [160 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim-reweight-30s.yml) single20 vs rearm, Korf50/Stress30, 30s, same branch instrumentation. No default change. Actual quality, timing, reweight and replay pending CI. Current recommended Dense32M+Reclaim20 unchanged. Public corpus is repeatedly reused and not independent generalization.

## Full single-pass and rearm results; wide 24-byte capacity (2026-12-09)

Run48107017730 artifact16193906651 SHA256 b172a1f4fafd1323917a72f8d4fece98e5637107809238c3b47102dd97e2fb11; run48107017690 artifact16188579747 SHA256 d7cda959a614a7b8ba048aad35298f4149f5935915a6594e4b0292df36c44eb6. Independently verified local ZIP SHA256, 1452/1452 path replay, paired boards/reference/IDs, lower/certificate consistency and branch accounting. DeepCubeA496 two-pass/single20 exact431/432, certified181 both, mean extra .282258/.274194, mean time22.944178/22.959800, peak RSS1372.965/1378.438MiB, reclaims205/204, reclaim total430.46725/325.726334s (-24.33%), W/T/L2/494/0. Korf50 exact29 both, mean extra1.04 both, own uniform length102.78→102.76 (unknown optima), certified8→7. Overall W/T/L3/643/0. Single20 reduces reclaim cost; keep old research recommendation (87.90% historical best, not attained here), use single20 as capacity pilot control. Rearm Korf50 exact29→28 extra1→1.12 W/T/L0/47/3, stress99.9667→100.0333 W/T/L0/29/1, switches35/19. Reject rearm. [CSV](../../benchmarks/single_rearm_30s_summary.csv).

New opt-in --wide-records, explicit separate 26-bit parent/index ID, 24-bit g (max16777215, fail on overflow), unchanged exact 125-bit key/h9/blank5/move2/open1 and 24-byte record. Dense index uses 6-bit tag, exact Key match, sentinel UINT32_MAX cannot alias IDs<48M. Original 25-bit ID/25-bit g and 7-bit tag retained as default template instantiation; wide only with dense single-pass ranked reclaim, no ranking/cache/rearm/potential. Capacity cap48M, rank bitset limit48M, unchanged 32-bit IDs and OPEN buckets. No silent truncation; theoretical path g limit is narrower than old layout. Local GCC C++20 -O3 -Wall -Wextra -Werror standalone copy of new record/index templates: PASS 3000000 field/index/mutation comparisons, 3 overflow rejection cases, 24 bytes. Full synthetic allocation and readback of all 32/40/48M records and occupied index words, initialized index 48/60/72M+1 slots; process peak RSS939008/1173376/1407872 KiB, fill+check .706374/.707640/.912151s. These are arrays only, no PDB/OPEN/reclaim; not a full solver memory result. [CSV](../../benchmarks/wide_record_micro.csv). Workspace CI compares old/new layout with identical cap and single-pass reclaim, paths/lower/branch counts. [320-search pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-wide-capacity-30s.yml) narrow32 vs wide32 (layout/tag control), wide40, wide48, Korf50/Stress30, 30s paired; additional rank48 audit. Whole-process RSS <=2GiB measured post-run, not enforced limit. Actual integration and performance pending. No runtime default change.

## Wide capacity pilot completed (2026-12-09)

Run48183359029 artifact16230486888 SHA256 e119c82f6bdb0e20ec28fefacf5e9270ee6c93507ca5c8230d239f19232b276f verified by local sha256sum and zip integrity check. Independent CSV replay320/320, unique IDs within each mode, paired board/reference matching, lower<=reference<=length where known, certificate equality, branch accounting and expansion sum checks passed. Korf50 baseline/wide32/wide40/wide48 exact30/30/29/30, mean extra1/1/1/.92, worst4 all, certified4 all, restarts12/11/31/1, reclaims39/40/2/0, max RSS1377.391/1372.531/1608.793/1854.031MiB; wide48 W/T/L2/48/0. Stress30 all mean99.9667 and all per-board lengths equal, unknown optima, wide48 peak RSS1867.367MiB, restart1, reclaims0. Full pilot maximum seconds30.119324 (wide40 stress), no >250ms overruns. Wide48 memory margin180.633MiB on these measured processes, not a guaranteed bound. CI workspace PASS256 boards/647 checks/40 reclaims/112 aborts/200 solved; 3M record checks/3 rejected; rank48 audit8492618 exact retained ranks, 9000004 bytes vs192000000 map. [CSV](../../benchmarks/wide_capacity_30s_summary.csv).

Freeze wide48 for [1938 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-wide-full-30s.yml), original reclaim20 vs narrow single20 vs wide48, 646 boards each, 20 shards, 30s, same branch profiling. This separates prior rebuild effect from capacity; current recommendation unchanged until quality and resource gates evaluated. Also register [fresh capacity validation](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-wide-fresh-30s.yml): fixed seed0x24D1209, 40 uniform and 40 MD>=86 solvable states, unknown optima, excludes public/own benchmark states, old+hard roots and exported labels, earlier fresh80 and prior stress30. Deterministic regeneration and checksums before solving. Compare narrow single20 32M vs wide44 and wide48, 240 searches, same 30s and branch stats. 44M exploratory alternative to preserve more memory headroom. Generator and workflows registered; fresh cohort generation, exclusion validation, and actual solving pending CI, no local fresh-result claim. Do not use fresh data for training; no exact rate claim on unknown optima. No runtime default change.

## Completed wide full/fresh evaluation; fixed post-incumbent weight pilot (2026-12-09)

Run48213491892 artifact16246545226 SHA256 142576e2d6b4476aac69f6394695e9294b9391e3351cb9464d35a58359ab1cc9; run48213491858 artifact16246342451 SHA256 2f58c55b5d76b02468578d2d1375d8640bbe54fc9829e1b2c41a215f98af956f. Actual local Python independent SHA256, ZIP integrity, all2178 path replays, case coverage, matched board/reference, bound/certificate consistency and branch identities/expansion totals. Fresh manifest hashes and exact input board mapping match; no overlap among the five evaluated corpora (fresh generator separately checked old/hard roots/labels and prior corpora in successful CI). DeepCubeA496 reclaim20/single20/wide48 exact434/436/435, mean extra.266129/.258065/.262097, certified183/184/182, mean time22.772399/22.764530/22.813060s, RSS1380.898/1377.848/1877.398MiB, reclaims209/211/3, reclaim seconds428.284383/327.003093/7.790865, W/T/L vs reclaim20 single2/494/0, wide3/491/2. Wide vs single2/491/3. Korf50 all exact30 and extra.96; OwnUniform100 mean102.76/102.72/102.70 unknown optima. Fresh uniform40 mean102.175 all, highMD40 mean115.075 all, all80 per-board lengths identical, max RSS1370.570/1734.406/1856.398MiB, reclaims69/13/0. Fresh manifest MD mean75.475/89.275 and hashes 5b2bebb4de00765f970e0cbf4f9c4fe3f71f8abe4726f61f777bca2e461020dc / c4d20e655ca6df909b790185005215bd0f861bcaa2a644db34130fdaec5f4942. No >250ms overruns in these runs; strict overruns reported. Do not promote wide capacity: near-zero reclaim cost does not translate to meaningful quality benefit. Single20 as next research baseline, preserve historical best and app defaults. [CSV](../../benchmarks/wide_full_fresh_30s_summary.csv).

Single20 DeepCubeA496 mean pre-incumbent expansions1913.1835 vs total18361910.0262 (0.01042%); post phase dominates expansion count. New opt-in --post-weight 1..4 overrides only actual weighted OPEN priority after first solution; existing adaptive policy and restart handling continue, but fixed value takes precedence in the forward workspace. Initial search, g/h lower bound, pruning, parent paths, capacity and reclaim unchanged. Restrict to plain packed single-pass portfolio without other ranking experiments. New packed adaptive incumbent trace (first_length, first_seconds, best_seconds, solution_updates; root goal 0; sentinel -1 for other uninstrumented searches) records each strict improvement at advance return before lower/proof exit. Timings include startup and are measured from solve start, not PDB load, and are observation times not exact instruction timestamps. Local standalone GCC C++20 -O3 -Wall -Wextra -Werror test PASS600000 weight selections, strict trace updates3, rejected4, root trace and argument checks. Not full solver verification. [240-search paired pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-post-weight-30s.yml) Single20 adaptive vs fixed1.0 (A* order) and1.2 after first incumbent, Korf50/Stress30, 30s, 32M, same branch stats. Trace checker requires coverage and valid monotonic time/length/update relations and reports mean/p95 first and best solution latency. Actual build and evaluation pending. No default change.

## Low fixed post-incumbent weights: completed; higher-weight sweep (2026-12-10)

Run48263911692 artifact16265509029 SHA256 d2ade26f0d6288ac232daf3f0ef68daa9726d9df0c7ccf8724b1171fabcb2bd5 independently verified in local container, ZIP integrity and replay240/240, unique case IDs, paired boards and references, bound/certificate and branch accounting, first/best time and update checks. Korf50 baseline/post1.0/post1.2 exact30/4/27, extra.96/37.96/9.52, worst4/62/54, all certified4, mean first length141.74 and per-case first length/pre-expansions identical (mean2043.06), mean first time.078301/.077062/.076770s, mean best time11.34851/.894148/4.547672s, mean updates18.74/1.08/2.38, post OPEN inserts/exp1.729981/2.119718/1.887885, post bound rejection per nonreverse child20.54296/0/11.89716%, restarts16/46/41. W/T/L0/4/46 and2/33/15. Stress30 mean final length99.9667/134.9667/110.7667, W/T/L0/3/27 and0/21/9, unknown optimum. No >250ms overruns; strict overruns still present. Earlier best time of low-weight modes indicates stagnation at worse solutions, not acceleration at equal quality. Reject both. [CSV](../../benchmarks/post_weight_30s_summary.csv).

Follow-up [320 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-post-weight-sweep-30s.yml) same Single20 32M baseline adaptive vs fixed post weights1.4/1.6/1.8, same Korf50/Stress30 and30s; no new search-policy implementation required. New IncumbentCheckpoints tracks best observed feasible length at fixed elapsed seconds0.1,0.5,1,2,5,10,20,30. Each strict update affects only checkpoints at or after its observed time, earlier values remain unchanged; -1 unsolved at checkpoint, carry solution forward even if search finished early; improvements after30s excluded from 30s checkpoint. Observations at advance return, not exact instruction timestamps. New CSV fields appended; existing incumbent trace unaffected. Local compiled GCC C++20 -O3 -Wall -Wextra -Werror actual standalone checkpoint header/test: 100000 randomized sequences x40 events (4M), 800000 oracle comparisons, boundary/root/invalid tests (3 rejected), wall0.08s RSS1664KiB. Python summary checks monotonic checkpoint lengths, parity, known reference, first/best time agreement (1us tolerance for serialized time) and no future-best leakage, reports coverage and quality among solved inputs. Integration and new benchmark pending CI. Checkpoints are from a 30s run, not independent short-budget results because adaptive policy depends on overall budget. Current Single20 research baseline and app defaults unchanged.

## Completed higher-weight sweep and warm-start hybrid (2026-12-10)

Run48431023895 artifact16350690543 SHA256 a4f8c1ea2803c7c3d55b7f88ecba5bdaa816fb1c59610e64ff436c5ea2a8c794 independently verified in local container: ZIP integrity, 320/320 path replays, unique cases, matching input/reference, lower/certificate, branch count identities and expansion totals, checkpoint monotonicity/parity/timing, no >250ms overruns. Korf50 baseline/1.4/1.6/1.8 exact30/26/14/9, extra.96/1.2/3/5.4, worst4/6/12/18, best time10.9885/7.0877/8.5491/12.4057s, post enqueued/exp1.737455/1.493829/1.285609/1.190045, bound/noninverse20.1199/31.4523/41.2226/45.5238%, W/T/L vs baseline 3/40/7,1/20/29,0/13/37. Stress30 mean99.9667/100.3/101.3667/103.7, unknown optimum. Lower branching alone not sufficient. Reject all fixed models for final quality. Baseline vs1.4 mean extra at .5/1/2/5/10/20/30s: 15.36/12.2/9.6/6.04/3.52/1.16/.96 vs5.88/3.88/3.04/2.24/1.8/1.44/1.2. At1s 68.20% reduction, at5s62.91%. All50 solved by .1s, so no missing-result bias here. Checkpoints depend on original30s budget; not independent short runs. [Summary](../../benchmarks/post_weight_sweep_30s_summary.csv).

Next opt-in --post-weight 1.4 --post-weight-until SECONDS (positive, below total budget). Fixed priority only while incumbent exists and elapsed time from solve start is before cutoff. Clip current advance interval to cutoff; clock checks and noninterruptible operations may overrun slightly. Keep OPEN, incumbent, lower, reclaim and shadow adaptive controller; after cutoff resume its current weight rather than reset. Existing --post-weight without cutoff still applies throughout the post-incumbent phase; defaults unchanged. Record fixed control interval count and expansions, audit <= post expansions, baseline zero and warm mode exercised. Local GCC C++20 -O3 -Wall -Wextra -Werror standalone exact new header/test PASS1600017 checks including nextafter boundaries and option validation, wall<.01s reported RSS1536KiB. Not integrated solver verification. [320 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-post-warmup-30s.yml) Single20 baseline vs warm2/5/10, Korf50/Stress30, same30s, checkpoints and branch counters. Freeze candidates before results; no DeepCubeA496 tuning. Actual effect and build pending CI. Current research baseline unchanged.

## Warm window results and one-way stall-triggered policy (2026-12-10)

Run48447390151 artifact16357024412 SHA256 75151847a9b3076f1349748cd3e053e06141d156d05f925440642c2babee426d. Independent local ZIP and all320 replay, paired board/reference/first length/pre-expansion, bound/certificate, branch totals, fixed expansion accounting and checkpoint timing/parity checks passed. Korf50 baseline/warm2/warm5/warm10 exact31/32/31/32, extra.92/.84/.88/.84, worst4 all, best seconds11.136183/7.579049/7.054289/7.877837, peak RSS1374.879/1369.859/1372.598/1369.801MiB. Warm2 W/T/L3/46/1, warm5 3/45/2, warm10 3/46/1. Stress30 lengths99.9667/99.9/99.9/99.9, all candidates1/29/0, unknown optimum. Warm2 first/best time improvement at best-quality observation, not termination speed; mean total28.670→28.553s. Korf50 1s extra12.32→3.88; 5s5.96→2.36; 10s3.52→1.64; 20s1.16→.96. All50 solved at .5s; at .1s warm2/5 coverage49/48 vs baseline50. Max30.085964s; zero >250ms overruns. Warm2 post branching1.81364 vs1.73871, bound15.92% vs20.14%, restarts31 vs17; quality gain despite larger branching. [CSV](../../benchmarks/warm_window_30s_summary.csv).

Freeze warm2 versus Single20 for full1292 searches on646 inputs, 20 shards max-parallel15, 30s, same memory and branch instrumentation, trace/checkpoint summaries. Candidate not promoted before full evaluation. Separately test one-way stall-based switch: fixed1.4 after first incumbent, stop if elapsed since last strictly improved observed incumbent reaches .25 or .5 seconds, cap5s from solve start. A retired warm phase never reactivates, even after restart/improvement. Clip advance interval to stall deadline, subject to existing noninterruptible operations. Preserve adaptive controller, OPEN, bounds, pruning. Default stall0 preserves existing behavior; positive requires fixed weight and cutoff greater than stall. Local actual standalone GCC C++20 -O3 -Wall -Wextra -Werror PASS2000012 checks, wall0.02s RSS1536KiB, randomized sticky switch and boundary/validation tests; full integration pending. 320 paired searches baseline/warm2/stall250/stall500 on Korf50/Stress30. No tuning on public496. No default or recommendation change. [Full workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-warm2-full-30s.yml), [stall workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-warm-stall-30s.yml).

## Full Warm2 and sticky stall results; independent 5s factorial (2026-12-10)

Full [run 48475357825](https://github.com/Neogr1/24-Puzzle/actions/runs/48475357825), artifact 16370188650, SHA256 781c0bba8e4f79bce3634ee01cb4a57a76c42e941fd9c4f59dd823999040529d. Stall [run 48475357719](https://github.com/Neogr1/24-Puzzle/actions/runs/48475357719), artifact 16369178051, SHA256 60d0f182911165e9cd4b21d44d7c64b9b6edb6a41d492a7bc1aebcd7b2e158f9. Both on 91f99e0bef175a6c02c7972a8cddb82cb0d332a7aa11a94c507d7d3c17f1f88a. Build/test and web smoke passed. Independent local ZIP integrity and digest, all 1612 legal path replays to goal, row uniqueness, paired board/reference and branch/expansion accounting passed; CI scoring and trace/checkpoint jobs passed. No local rerun of solver. See [CSV](../../benchmarks/warm2_full_stall_30s_summary.csv).

Full baseline vs Warm2: DeepCubeA496 exact 438/440, mean extra .245968/.237903, worst 6/4, best observed solution time 5.8007/3.6480s, total 22.648/22.355s, peak RSS 1375.297/1378.973MiB, W/T/L 3/490/3. Korf50 exact31/30, extra .84/.92, worst4/4, W/T/L1/46/3. Own uniform100 lengths102.74/102.62, W/T/L4/96/0, optima unknown. Total W/T/L8/632/6. DeepCubeA496 checkpoint extra at 1/5/10s: 6.5242/2.0363/.8831 -> 2.2258/.9758/.4919; not independent short-budget runs. Full DeepCubeA496 all-phase legal/exp3.2461/3.2328, nonreverse/exp2.2461/2.2328, enqueued/exp1.5542/1.6021. No >250ms overruns. Stall pilot Korf50 all four exact30, extra .96, worst4; Warm2/stall250/stall500 W/T/L2/46/2,1/48/1,2/46/2; best observed times baseline/warm2/stall250/stall500 10.4614/6.2804/7.0860/6.6416s. Stress30 lengths99.9667/99.9/99.9/99.9, each candidate1/29/0, unknown optimum. Do not promote any candidate for 30s: Korf regression and modest paired final improvement; keep Warm2 for short-budget study and deprioritize stall.

Next [run 48573125335](https://github.com/Neogr1/24-Puzzle/actions/runs/48573125335) commit 74b262b04f54c59115e839721750fcff5982637aaabbe8e6f8436942b41ee35b: independent 5s runs, 3 post-incumbent policies (adaptive, fixed1.4 until 2s then adaptive, fixed1.4 throughout) x 2 record budgets (8M,32M), Korf50 and own_uniform100, 900 total solves, 10 shards, order rotated, same 6666 and instrumentation, single CPU pinned. Freeze candidates before results; do not tune on DeepCubeA496. Selection: paired solution length, exact-match/mean extra on known labels, tail, runtime, memory, branching, and replay. Own uniform is upper-bound comparison only. Defaults and research recommendation unchanged. 

### Paired time and difficulty audit

Independent local rerun of the audit against full/stall ZIPs: all 1612 paths replayed, paired inputs/references matched and branch/expansion identities passed. Added [score_paired_time.py](../../tools/score_paired_time.py) (commit c803cb6ac2e56fc857bd842de68ba7d2509f66e03e9557d563386b44838767ad), tested on all five suite directories plus synthetic solved/unsolved and exact sign-test cases. It enforces exact mode filenames, unique case coverage and paired identity, keeps unsolved outcomes in W/T/L and exact-rate denominators, and excludes checkpoints beyond the requested budget. Mean length delta uses jointly solved pairs only; unknown optima remain blank. Use existing replay/checkpoint audits as separate validation. Example: `python3 tools/score_paired_time.py results/deepcubea496_30s --count 496 --budget 30 --modes warm2`.

DeepCubeA496 baseline/Warm2 exact counts at .1/.5/1/2/5/10/20/30s: 4/72/128/182/275/354/425/438 vs 24/149/209/247/328/398/433/440. At .1s solved 488/493; both solved all at .5s onward. At 5s W/T/L126/365/5, mean paired delta -1.06048, worst regression +2, exact two-sided sign p=2.275e-31; at return 3/490/3, mean delta -.00806, p=1.0. Descriptive unadjusted tests on fixed corpus; not evidence of independent short-budget performance or population-wide generalization. At return optimal length strata <=80,81-90,91-100,101+ have n68/191/203/34, baseline exact68/187/167/16, warm2 exact68/187/168/17. At 5s corresponding exact62/137/74/2 vs63/155/102/8, mean paired deltas -.0294/-.5550/-1.6158/-2.6471. Hard cases remain priority; runtime cannot use known optimal distance as a feature. No additional tuning on public evaluation data; wait for independent 5s factorial before selecting a policy.

### Independent 5s factorial completed (2026-12-11 KST)

[Run 48573125335](https://github.com/Neogr1/24-Puzzle/actions/runs/48573125335), commit 74b262b04f54c59115e839721750fcff5982637aaabbe8e6f8436942b41ee35b, artifact 16419333855 SHA256 14f762eec7c521aa656fc3fc17d37151c129b079d2b9d98291a3e47d540cdc4b. All 10 comparison shards and summary succeeded. Independent local ZIP CRC/digest and 900 legal path replays, paired identity/coverage, lower/certificate inequalities, branch identities, expansion totals, checkpoint monotonicity/parity, first/best/return time ordering passed. CI scoring and trace/checkpoint audits passed. No local solver rerun. [Summary CSV](../../benchmarks/weight_memory_5s_summary.csv).

Korf50 baseline8/warm28/fixed8/baseline32/warm232/fixed32 exact14/15/13/14/18/13; extra2.32/2.08/2.24/2.28/1.88/2.24; worst8/6/6/8/6/6. OwnUniform100 mean lengths104.24/103.58/103.74/104.10/103.44/103.66 (optima unknown). Warm232 vs baseline32 W/T/L7/43/0 and24/76/0, respectively; exact two-sided sign p=.015625 and 1.19209e-7, descriptive unadjusted on selection corpora. Warm232 vs warm28 W/T/L4/46/0 and8/91/1. Warm28 restarts27+54 vs Warm232 zero, no reclaims in any arm; peak observed warm232 nodes11,126,323. At 32M capacity, Warm2 returns better solutions despite lower expansion rate: Korf 909673->888732 exp/s, enqueued/exp1.6925->1.8331, bound/noninverse24.0752%->16.7601%; own 915594->889788, 1.7179->1.8613,22.8949%->15.2909%. Warm232 mean final solution discovery1.89793/2.01394s vs baseline3.03126/3.07868s, not termination time. Peak RSS822.488MiB across both suites. All 900 solved; no >250ms overruns, max observed overrun43.996ms across all arms. None meets final quality gate.

Freeze Warm2 32M versus baseline32 for independent 5s public496 verification (992 solves), [run 48675613849](https://github.com/Neogr1/24-Puzzle/actions/runs/48675613849), commit 30c3343453a635c90190c046961d93dd22b1d1f008ec87311dcee535115c5b48. Identical flags/corpus, 10 shards, rotated pair order, single pinned CPU, replay/trace/checkpoints and paired-time/difficulty summaries. Public496 has already been evaluated at 30s, so this is not an untouched holdout; freeze candidates and do not tune from this run. True independent generalization needs new seeds and independently verified labels. Existing default/30s recommendation unchanged.

### Independent 5s public corpus validation (2026-12-11 KST)

[Run 48675613849](https://github.com/Neogr1/24-Puzzle/actions/runs/48675613849), commit 30c3343453a635c90190c046961d93dd22b1d1f008ec87311dcee535115c5b48, artifact 16470082893 SHA256 72966dfe786f098837209ce7d50a4813607a1a7f6990cd747281f14c6c13f5ec. Finished 08:58 KST. Local SHA/ZIP, 992 legal path replays, unique coverage, paired board/label identity, bound/certificate inequalities and branch identities checked. CI score and checkpoint checks succeeded. [CSV](../../benchmarks/warm2_full_5s_summary.csv). Baseline/Warm2 exact336/360 of496, extra.879032/.673387, mean relative error .923340/.704371%, worst8/8, mean4.560136/4.527656s, certified73/78, RSS810.090/829.648MiB, W/T/L48/444/4, mean paired length difference -.205645, exact sign p=1.30653e-10 (descriptive). Both solve all; no >250ms overrun, max .040961/.057656s. 5s strata exact64/157/107/8 vs65/167/118/10, n68/191/203/34. Warm2 becomes 5s research reference, not app default or 30s recommendation. Public496 not untouched; no tuning on its individual boards. 

### Incumbent corridor pilot and stronger PDB comparison

Build induced graph of all states within radius r of any state of the incumbent using multi-source BFS; then BFS from input to goal in this graph, with exact state identity. This is not the old independent window refinement: arbitrary crossings between different path sections are included. Only replace with shorter replay-valid complete paths, preserve incumbent on timeout. [Pilot source](../../tests/corridor_pilot.cpp), [CSV](../../benchmarks/corridor_pilot_summary.csv). Standalone GCC C++20 -O3 -Wall -Wextra -Werror PASS synthetic loop/detour/optimal/illegal cases. Local 150 Warm232 paths from run48573125335 (Korf50 and OwnUniform100), radii4/6/8, cap150000, extra wall budget100ms each. All450 complete neighborhoods, no timeout, no improvements; max nodes138661, largest observed call69.536ms, total command walls .13/.81/6.45s, peak RSS14708KiB. Offline addition to original 5s, NOT fair same-budget solver comparison; already no benefit even with extra budget, reject this radius/cap. No public496 tuning, no solver integration. 

[Run 48678500763](https://github.com/Neogr1/24-Puzzle/actions/runs/48678500763), commit 386e083395824b6b9d2887dbe2853e19faf0a2c56d41986050e2a38435aca8ed: Warm2 32M four arms component/direct/multi/dynamic. Use existing 6666 and 6666b zero-aware files from run47648344624. Direct single isolates lookup backend; multi maxes fixed additive partitions and symmetry; dynamic maximizes disjoint residual covers across both partitions. These options existed, but combination with packed Warm2 and same 5s budget is new. Korf50/OwnUniform100, 600 planned solves, ten paired shards, pinned single CPU, rotated mode order, score/replay/checkpoint/paired-time aggregation. No candidate promotion until full verified results. First shard failed apt update (Microsoft third-party repo HTTP403), remaining shards in progress; retry request rejected while run active. Do not duplicate running jobs. No new solver algorithm integrated; future priorities stronger admissible abstractions and genuinely global learned guidance (not only equal-bucket tie breaks), and shared-frontier bidirectional search with valid bounds. 
