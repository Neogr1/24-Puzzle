# Quality baselines and reference corpora

[Latest results](../../README.md) · [Model 33 measurements](../../benchmarks/relative_robust)

[Documentation index](../README.md) | [한국어](quality.ko.md)

## Quality-v2 baseline and completed experiments

[Quality-v2 run 47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449): 746 replay-validated searches.

| Corpus / budget | Solved | Exact length | Certified | Mean length | Mean extra | Worst extra | Mean search s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| DeepCubeA496 / 10s | 496/496 | 345/496 | 84 | 90.165 | 0.754 | 8 | 8.762 |
| OwnUniform100 / 10s | 100/100 | unknown | 5 | 103.620 | unknown | unknown | 9.713 |
| Korf50 / 5s | 50/50 | 11/50 | 1 | 104.300 | 3.52 | 16 | 4.973 |
| Korf50 / 10s | 50/50 | 14/50 | 1 | 102.940 | 2.16 | 8 | 9.873 |
| Korf50 / 20s | 50/50 | 20/50 | 1 | 102.540 | 1.76 | 6 | 19.674 |

[CSV](../../benchmarks/quality_v2_baseline.csv). Public reference exact-length rate 69.56%, below the competitive gate. Historical DeepCubeA timing is not a matched hardware comparison.

Reverse pilot ([run 47667435530](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435530)): baseline 1.872%, reverse10 1.951%, reverse20 2.030% mean Korf50 error. Reverse budget is a ceiling, not fixed consumption (mean actual reverse times 0.045/0.052 s). Dynamic covers ([run 47668535344](https://github.com/Neogr1/24-Puzzle/actions/runs/47668535344)): baseline 2.032%, dynamic 2.077%, dynamic + fingerprint 2.114%; incremental evaluation 0.150436 → 0.163950 s per 1M moves. Initial bound gain 0.20 Korf50 / 0.06 OwnUniform100. Both pilots remain optional. [Reverse CSV](../../benchmarks/reverse_summary.csv) · [Dynamic CSV](../../benchmarks/dynamic_summary.csv).

Compact generation ([run 47668838239](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239)): six-tile group 0, all 127,512,000 base bytes identical; all 21,630,269 zero-aware overrides match decompressed SHA-256. Peak RSS 1,206,948 → 646,192 KiB (-46.5%), wall time 115.91 → 124.64 s. Seven-tile pilot is separate. [CSV](../../benchmarks/compact_generation.csv).

## Grouped OPEN result and new competitive objective

[Run 47664251454](https://github.com/Neogr1/24-Puzzle/actions/runs/47664251454): 320 replay-validated solutions, 10 s.

| Mode | Korf50 mean | P95 | Exact length | Mean search | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original 5M | 2.10% | 5.94% | 16/50 | 9.876 s | 100.63 |
| Grouped 5M | **1.91%** | **4.35%** | 16/50 | **9.864 s** | 100.63 |
| Grouped 8M | 2.55% | 7.55% | 16/50 | 9.873 s | 100.90 |
| Original 8M | 2.71% | 7.48% | 14/50 | 9.884 s | 101.37 |

Grouped 5M meets the former 2% / 5% milestone and becomes the recommended historical configuration. Its mean expansions increase from 7,523,791 to 8,700,127 (+15.6%). More records did not improve solution quality. [CSV](../../benchmarks/grouped_open_summary.csv).

New final objective: independently developed solver with >=99% exact length, <=0.02 mean extra moves, <=2 worst extra moves, <=5 s mean search and 100% coverage on the public reference corpus. Competitive milestone: >=97%, <=0.08 mean extra, <=4 worst extra, <=10 s. See [benchmark protocol v2](../../benchmarks/PROTOCOL_V2.md) for historical DeepCubeA comparison, fixed corpus roles and measurement rules. The current champion is being measured on the full 496-case reference, new OwnUniform100 and Korf50 time curve.

## External reference evaluation

| Corpus | Cases | Mean reference length | Purpose |
| --- | ---: | ---: | --- |
| Korf50 | 50 | 100.78 | Development |
| DeepCubeA holdout | 100 | 88.47 | External evaluation |
| DeepCubeA reserve | 396 | 89.65 | Independent final evaluation |
| DeepCubeA full | 496 | 89.41 | Published corpus reproduction |

All 496 published reference paths replay successfully. The reference optimal lengths are attributed to the PDB results in Agostinelli et al. (2019); the full corpus includes the two subsets. The 100-case split is deterministic and fixed before the new benchmark. [Corpus provenance and validation](../../benchmarks/CORPORA.md) · [External benchmark workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-deepcubea.yml).

Zero-aware lookup now uses a 256-rank block directory to limit binary search within the existing sparse records. The disk format and heuristic values are unchanged.


## DeepCubeA100 results

[Run 47649338954](https://github.com/Neogr1/24-Puzzle/actions/runs/47649338954), 100 paired boards, 10 s, 3M records. All 400 paths were replay-verified when recovering the shard results.

| Mode | Solved | Mean error | P95 error | Exact length | Mean search time |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 100/100 | 1.58% | 5.88% | 57/100 | 9.325 s |
| Multi partition | 100/100 | 1.50% | 6.06% | 58/100 | 9.306 s |
| Zero-aware | 100/100 | **1.04%** | **4.26%** | 65/100 | **9.115 s** |
| Zero-aware + multi | 100/100 | 1.13% | 4.94% | 65/100 | 9.122 s |

Both zero-aware configurations meet the 2% / 5% goal on DeepCubeA100. The harder Korf50 and untouched DeepCubeA396 reserve remain separate evaluation targets. [Summary CSV](../../benchmarks/deepcubea100_summary.csv) · [Per-case lengths](../../benchmarks/deepcubea100_results.csv).

## Korf50: 10-second quality benchmark

[GitHub Actions run 47544676580](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580). All 50 reference boards, 6666 PDB, 1.5M search records, single-threaded. Reference optimal lengths are used only for evaluation.

| Metric | Fixed schedule | Adaptive |
| --- | ---: | ---: |
| Solved | 50/50 | 50/50 |
| Exact-length paths | 3/50 | 7/50 |
| Mean solution length | 110.54 | 104.82 |
| Mean actual error | 9.52% | **3.95%** |
| P95 actual error | 23.30% | 9.26% |
| Mean search time | 4.159 s | 10.013 s |
| Mean expansions | 1,819,467 | 4,816,688 |

Mean error target: ≤5%, achieved on this corpus. [Per-case CSV](../../benchmarks/korf50_full.csv) · [Full artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580/artifacts/15943560963).

## Uniform solvable boards

GitHub Actions [run 47541531730](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730), 10 identical boards, seed 42, 10 s and 1.5M search-record limit per case, diagonal symmetry, single-threaded search. Times exclude PDB loading.

| Metric | 55554 | 6666 |
| --- | ---: | ---: |
| Solved | 10/10 | 10/10 |
| Certified optimal | 1/10 | 1/10 |
| Mean solution length | 115.4 | **109.0** |
| Mean lower bound | 88.8 | **91.0** |
| Mean gap upper bound | 28.44% | **18.56%** |
| Mean search time | 3.927 s | **3.328 s** |
| Mean expanded nodes | 1,997,802 | **1,749,281** |

Gap upper bound = mean of (solution length / lower bound − 1) per board. The actual suboptimality can be smaller.

| Case | 55554 length | 6666 length | 55554 LB | 6666 LB |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 123 | 121 | 93 | 93 |
| 1 | 137 | 133 | 97 | 99 |
| 2 | 130 | 124 | 94 | 96 |
| 3 | 95 | 93 | 87 | 91 |
| 4 | 68 | 68 | 68 | 68 |
| 5 | 135 | 143 | 99 | 101 |
| 6 | 137 | 117 | 99 | 101 |
| 7 | 79 | 75 | 69 | 73 |
| 8 | 137 | 115 | 97 | 99 |
| 9 | 113 | 101 | 85 | 89 |

[Per-case metrics](../../benchmarks/ci_6666.csv) · [Full CI artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730/artifacts/15941931275)

## Quality-first 30-second research phase (2026-12-08)

Temporarily increase the development search limit to 30 seconds per board. Preserve the final five-second mean target and quality goals. Phase A: at 30s require 100% solved, >=97% exact, <=0.08 mean extra, <=4 worst extra, then >=99%, <=0.02, <=2. Phase B: freeze a repeatedly validated, robust candidate and measure 30/20/15/10/7/5s curves while preserving final quality. Single CPU and 2GiB peak RSS resource goals remain. Separate gains due to more time from actual algorithmic gains. No change to recommended model or runtime defaults.

[30s baseline](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-quality-30s.yml): frozen Direct 6666 5M, DeepCubeA496, OwnUniform100, Korf50, 646 searches. [30s paired pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio-30s.yml): Direct5M, Gated5M, Gated8M, Epoch8M(2500ms), Korf50/Stress30, 320 searches. Preserve in-flight historical 5/10s run 47943155081. Do not overwrite earlier baseline CSVs. New results pending. See [PROTOCOL_V2](../../benchmarks/PROTOCOL_V2.md) for gates and reporting.

## Completed 30-second baseline (2026-12-08)

[Run 47944662325](https://github.com/Neogr1/24-Puzzle/actions/runs/47944662325), commit 5cce8234, artifact 16116904362 SHA256 verified locally 67a9c6967afa2d3b680701d2c87327b1f0ba23eefd87c329294a4aaa9dc18986. Independent Python 646/646 path replays, unique IDs/coverage and lower/reference/path/certificate flags checked; not an independent optimality proof. Twenty shards, one pinned CPU per process, environment/raw CSV/time/metrics JSON in artifact. [Summary](../../benchmarks/quality_30s_baseline.csv), [strata](../../benchmarks/quality_30s_strata.csv). DeepCubeA496 solved496/496, exact372/496(75%), certified88, mean extra0.6370968, P95 extra4, worst10, mean25.2323s, peak RSS969.227MiB. Korf50 exact20/50, mean extra1.76, worst6, mean29.4639s. OwnUniform100 mean length103.72, certified5, unknown optima, mean28.7136s. DeepCubeA496 d>100 exact9/34, certified0, extra2.6471, worst10: prioritize hard tail. Different time budgets and hosts from prior 10s run; not an algorithmic gain. Final target unmet; default unchanged. Existing 30s portfolio and learned ranking continue, split WD audit parallel.

## Completed gated8M 30s full evaluation (2026-12-08)

Run 47958954518, artifact 16124285914 SHA-256 f959125783519e6f6a879833676c75e1df73bc115c67cc3f62a29bd9248952d4 verified. Independent replay 646/646, matched board IDs/reference against Direct 5M artifact16116904362 (also replayed). DeepCubeA496 exact388/496, certified107, mean extra0.5040323, P95 2, worst6, mean24.54735s, RSS722.58594MiB, restarts1846, W/T/L33/457/6. Korf50 exact23/50, extra1.52, worst6, mean29.47459s, RSS722.05859MiB, W/T/L8/39/3. OwnUniform100 mean length103.30, certified5, unknown optima, mean28.73702s, RSS705.57031MiB, W/T/L17/81/2. Separate runners; not controlled latency comparison.
[CSV](../../benchmarks/gated8m_quality_30s.csv). Promote as 30-second research recommendation; preserve runtime defaults and historical budget recommendations. Consistent direction with earlier paired and independent results. Quality goals still unmet.

## Completed Gated8M/16M full paired branching evaluation (2026-12-08)

[Run 47991932737](https://github.com/Neogr1/24-Puzzle/actions/runs/47991932737), commit 22594904, [artifact 16139696564](https://github.com/Neogr1/24-Puzzle/actions/runs/47991932737/artifacts/16139696564), SHA-256 71c6ac82a21d2704817b058ee638dc8df11d8259b213243ca1dd668ce3976c38. [CSV](../../benchmarks/capacity_full_branch_30s_summary.csv).

Independent Python replay 1292/1292, matched case/board/reference, valid lower/reference/path lengths, certificate flags, pre/post accounting identity and expansion totals. Twenty shards, one CPU per search, 30s and identical branching instrumentation. DeepCubeA496 8M→16M exact383→410, certified107→144, mean extra0.520161→0.395161, P95 2→2, worst6→6, mean24.5531→23.4468s, peak RSS722.234→1030.813MiB, W/T/L36/454/6. Korf50 exact22→24, extra1.56→1.40, worst6→4. OwnUniform100 mean length103.24→102.92 (unknown optima), W/T/L13/84/3. Promote 16M for 30s research only; preserve runtime defaults and historical short-budget recommendations and independent prior 8M measurements.

DeepCubeA496 legal/generated/enqueued branching 3.25377/2.25377/1.64868→3.24739/2.24739/1.66420. Pre-incumbent enqueued 2.34276 both, post1.64861→1.66413. Expansions9,936,705,928→9,197,744,266 and restarts1794→688. Lower enqueued branching alone is not a quality guarantee; capacity and restart history change the expanded population. Profiling overhead not separately measured. Optimality relies on reference lengths or solver certificates, not an independent proof. Quality gates remain unmet.

## Packed32M full paired promotion (2026-12-08)

[Run48029154659](https://github.com/Neogr1/24-Puzzle/actions/runs/48029154659), artifact16158290269 SHA256 0a0c274b559234e3f7b2b6d810c49615341a4b0467501af95c7ff8e206c9b5c4, independently checked. 1292/1292 path replay, matching board/reference and IDs, lower/reference/length and certificate consistency, branch accounting and expansion equality. DeepCubeA496 16M→packed32M exact411→428 (86.29%), certified145→181, mean extra0.391129→0.306452, worst6→6, time23.498831→22.933226s, RSS1031.246→1432.984MiB, W/T/L24/470/2, restarts666→247, OPEN/exp1.664814→1.586711, bound prune23.4820→26.8041%. Korf50 exact24→28 extra1.48→1.12, W/T/L7/43/0; OwnUniform100 length103.04→102.88 W/T/L14/82/4, unknown optima. [CSV](../../benchmarks/packed32_full_30s_summary.csv). Promote frozen packed32M without new index for 30s research; runtime defaults and historical short-budget recommendations unchanged. Not pure representation comparison; repeated public evaluation, no independent generalization claim. Quality targets not met.

## Dense32M+Reclaim20 full paired promotion (2026-12-08)

Run48058337885 artifact16171175429 SHA256 931da1e7046cebdf54f080b731abb55de3ca07296ccdec68c6f7ca89b56c6efc independently checked. 1938/1938 independent replay, matching case/board/reference, certificate/bound and branch expansion accounting. DeepCubeA496 packed/dense/reclaim exact430/429/436, certified181/185/186, extra0.302419/0.306452/0.258065, worst6 all, seconds22.888599/22.665288/22.667116, peak RSS1435.293/1366.617/1375.387MiB, restarts252/261/107, enqueued/exp1.585454/1.592041/1.547585, W/T/L reclaim10/486/0; 219 successful reclaims and432.374712s total reclaim cost. Korf50 exact28/28/31 extra1.08/1.08/.92; OwnUniform100 mean102.80/102.82/102.72 unknown optima. Reclaim vs packed across646 inputs W/T/L18/628/0. Strict >30s 315/311/310 of496, max30.086487/30.079703/30.098499, >30.25s zero. Promote frozen Dense32M+Reclaim20 for 30s research only, all historical/default configurations retained. Repeated public test comparison not an independent generalization claim. [CSV](../../benchmarks/reclaim_full_30s_summary.csv). Intermediate/final quality gates unmet.

### Five-second research history (2026-12-14)

Warm2 was the web default at the time. Mix3 Wide retains the initial widths 512/2048/8192/32768 and increases to 65536 from the fifth pass. [Paired comparison](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310):

| Model | Corpus | Exact length | Mean extra | Worst extra | Mean time | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Warm2 | DeepCubeA496 | 349/496 | 0.738 | 8 | 4.538s | 791.238 |
| Mix3 Wide | DeepCubeA496 | 367/496 | 0.573 | 4 | 5.002s | 615.969 |
| Warm2 | Fresh100 | unknown | unknown | unknown | 5.020s | 825.090 |
| Mix3 Wide | Fresh100 | unknown | unknown | unknown | 5.003s | 615.930 |

All solved. Wide W/T/L52/423/21 on public496 and18/78/4 on Fresh100 (mean lengths103.34 vs103.00). Fresh100 optima unknown. Wide remains a research candidate: the strict mean five-second target is slightly exceeded, and individual regressions remain. Historical Warm2 numbers are from different runs. [Research record](../research/vector-persistent-beam.md).
