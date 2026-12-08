# Heuristics and PDB experiments

[Documentation index](../README.md) | [한국어](heuristics.ko.md)

## Directional distances (research)

Takahashi's [Inversion and Walking Distance](https://michael.kim/blog/puzzle/) are useful alternatives to Manhattan distance. For width 5, a vertical move changes row-major inversions by at most 4 and a horizontal move leaves them unchanged (transpose both positions and labels for the horizontal analogue). The per-direction ceil(I/4) bound is rounded up to the required directional movement parity. Do not add it directly to MD or PDB; combine same-direction bounds by max, then add the two directions.

Root audit on the 646 recorded quality-v2 boards: directional inversion + LC improves only 2/646 over LC, by at most 2 moves, so inversion remains audit-only. [CSV](../../benchmarks/inversion_audit.csv). For a stronger alternative, the new WalkingTable implements exact BFS over goal-row count matrices with a blank row; the same table is queried on the transposed board for horizontal moves. A combinatorial prefix rank avoids a sparse hash table for the 65,650,495 abstract states (62.61 MiB distance payload, plus indexing). `walking-generate`, `walking-validate`, and `distance-audit --walking` are experimental commands; the normal solver and default profile remain unchanged pending root dominance and timing measurements. Four-wide regression checks 24,964 states and max axis distance 35. [Audit workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-directional.yml).


## Seven-tile base PDB built

[Successful pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239), group `0_1_2_5_6_7_10`: 2,422,728,000 base distances, 4,066,649,868 expanded abstract states, 459,073,045 peak frontier records (2,295,365,225 bytes payload), 2569.03 s generation including raw write, gzip round-trip SHA-256 match. The [artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239/artifacts/15997104604) is 659,419,042 bytes including metadata and archive. This is one group, not a full partition; the runtime and memory for solving are not yet measured.

The [7665 audit](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-seven.yml) reuses the artifact, verifies the raw digest, generates remaining base groups, and measures bound dominance and full/incremental evaluation cost for original 6666 zero-aware, base 7665, and their maximum. `--base-pdb 7665` allows the mixed model without requiring nonexistent seven-tile zero-aware files. Exact shallow BFS and incremental validation are required before a full performance comparison. RSS and environment logs are collected. No change to default solver.

## Compact PDB generation and seven-tile pilot (experimental)

`--compact-generate` uses one byte of component visitation flags per ordered tile tuple, instead of a 25-bit position mask in a 32-bit integer. Free-space layouts are enumerated once per occupancy subset and indexed by a bitmap with population-count prefixes. The frontier stores the tuple and component ordinal in five bytes and consumes deque entries as it expands. For seven tiles, all 480,700 occupancy subsets have at most six free-space components. The dense distance + visited arrays require 4,845,456,000 bytes, versus 12,113,640,000 bytes for the former layout (before frontier/index overhead). The original generator remains available for smaller patterns.

The experimental 7665 partition is base-only: the current sparse zero-aware format cannot encode all seven-tile ranks. Runtime residual packing supports three or four bits, falling back to raw if needed. The [generation workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/generate-compact.yml) compares complete six-tile base and zero-aware outputs byte-for-byte, measures RSS/time, then attempts a single seven-tile base group subject to available RAM/disk and frontier limits. It does not yet claim a complete seven-tile solver or measured speed/quality gain.

## Dynamic disjoint PDB covers (experimental)

The current 6666 partition and its transposed view supply eight six-tile patterns. There are ten maximal disjoint covers: two complete four-pattern partitions and eight three-pattern covers. `--dynamic-partitions` evaluates the maximum of these additive cost partitions, adding Manhattan distance for uncovered tiles. Equivalently, add the largest sum of nonoverlapping pattern residuals to total Manhattan distance. Since each cover charges each moved tile at most once, the bound is admissible; exact zero-aware patterns also preserve consistency. No additional PDB files are required. The incremental evaluator updates only the affected pattern in each symmetry and recomputes the small cover maximum; fixed-partition lazy skips are bypassed for this mode. The option supports one or two zero-aware six-tile partitions with transpose symmetry.

[Paired experiment](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-dynamic.yml) compares the champion, dynamic covers, and dynamic covers + fingerprint on Korf50/Stress30 at 10 s / 5M records. Root-heuristic audits on Korf50 and OwnUniform100 measure actual bound gains, independently of wall-clock search noise. Full/incremental equality, dominance and depth-14 BFS checks accompany the run. New options remain experimental until results are available.


## Table-driven linear conflict (Korf50)

[Run 47658362741](https://github.com/Neogr1/24-Puzzle/actions/runs/47658362741), 200 replay-validated paths, 10 s / 5M records.

| Configuration | Mean error | P95 | Exact length | Mean time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 2.92% | 7.55% | 10/50 | 9.945 s | 4,958,015 |
| Fast Lines | 2.56% | 6.67% | 13/50 | 9.934 s | 5,330,335 |
| Fast State + Bucket | 2.38% | 6.25% | 15/50 | 9.885 s | 6,215,002 |
| All three | **2.03%** | **5.71%** | **16/50** | **9.876 s** | **6,989,385** |

All solved 50/50. The combined configuration improves expansions by 41.0%. Incremental heuristic evaluation for 1M moves: 0.195536 s → 0.149954 s, equal checksum 81831694. Depth-14 validation passed (218,893 states, 728,278 directed moves). [CSV](../../benchmarks/fast_lines_summary.csv).

## Six-tile ranking results (Korf50 and Stress30)

[Run 47663485038](https://github.com/Neogr1/24-Puzzle/actions/runs/47663485038): 240 searches completed, all solved and replay-validated, 10 s / 5M records.

| Ranking | Korf50 mean error | P95 | Exact length | Mean search time | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original | 2.111% | **4.35%** | 14/50 | 9.882 s | **100.77** |
| Fixed six | **2.031%** | **4.35%** | **16/50** | 9.880 s | 100.83 |
| Split 3+3 | 2.112% | 5.94% | 15/50 | 9.881 s | **100.77** |

The Korf50 P95 goal is met by the original and fixed ranking in this run. Neither meets the unrounded 2% mean target. Stress30 optima remain unknown. The previous best mean (2.029%) remains the recommendation.

| Microbenchmark | Original | Fixed six | Split 3+3 |
| --- | ---: | ---: | ---: |
| 2M ranks, median of 3 | 10.823 ms | 9.963 ms | 6.001 ms |
| 1M incremental heuristic moves | 135.571 ms | 137.360 ms | 139.594 ms |

All 127,512,000 valid six-position permutations matched the original rank. Full heuristic and incremental checksums matched (81831694); depth-14 validation passed (218,893 states, 728,278 moves). The split rank's isolated speedup does not carry over to incremental evaluation. Keep ranking optional pending repeat and combined measurements.

[Rank summary](../../benchmarks/rank_summary.csv) · [Stress summary](../../benchmarks/rank_stress_summary.csv) · [CI microbenchmark](../../benchmarks/rank_ci_micro.csv) · [Heuristic timings](../../benchmarks/rank_heuristic.csv).

## Six-tile permutation ranking (experimental)

`--rank-fixed` specializes the lexicographic partial-permutation rank for six tiles. `--rank-split` uses a 384 KiB table of three-position masks and rank contributions, reducing the number of population counts from four in fixed mode to three. Both return the original archive index. Other pattern sizes retain the generic rank function.

Local standalone C++ microbenchmark, GCC -O3, 2M valid six-position tuples, median of three trials: reference 29.116 ms, fixed 24.196 ms, split 22.274 ms, equal checksum 127509969505357. These are ranking-only times, not full solver times. [CSV](../../benchmarks/rank_micro.csv). [Paired full benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-rank.yml) checks all 127,512,000 ranks and compares three configurations on Korf50 and the same Stress30 inputs.

## Table-driven linear conflict (implementation)

`--fast-lines` replaces repeated line LIS computations with a 7,776-byte lookup table and incremental base-six row/column codes. The heuristic value is unchanged. The Korf50 [ablation workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-lines.yml) checks exact heuristic equality and compares four configurations at the same search budget.

## Zero-aware and alternate partitions

The sparse zero-aware supplement stores only blank-connected components whose distance exceeds the blank-independent minimum. No distance quantization is used. In an independent explicit-blank 0-1 BFS test, 303,600 abstract states (3 tiles) and 6,375,600 states (4 tiles) matched exactly; 1,448 and 67,651 states respectively had stronger values. The three-tile test is part of CTest.

An alternate connected six-tile partition (`6666b`) is available. The maximum across both disjoint sums and their diagonal reflections is admissible. `--zero-aware` requires a matching `.bin.zero.gz` file per group. The benchmark compares baseline, sparse zero-aware, multiple partitions, and their combination, all at 3M records. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-zero-aware.yml).

```sh
./build/puzzle24 generate --pdb 6666 --zero-aware
./build/puzzle24 generate --pdb 6666b --zero-aware
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --packed-pdb --compact --adaptive --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Zero-aware and alternate partition results (Korf50)

[Run 47648344624](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624), 50 boards, 10 s, 3M records, adaptive / compact / packed. All 200 searches completed; the summary job failed due to overlapping filename prefixes. Results below are recomputed from the ten shard artifacts.

| Mode | Mean actual error | P95 error | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 3.23% | 7.69% | 11/50 | 10.008 s | 6,688,095 |
| Zero-aware | 3.27% | 7.62% | 9/50 | 10.006 s | 5,514,507 |
| Two partitions | 3.40% | 7.69% | 12/50 | 10.009 s | 5,460,649 |
| Zero-aware + two partitions | **2.98%** | **7.34%** | 11/50 | 9.957 s | 3,907,679 |

All configurations solved 50/50. The best configuration improves mean quality but does not reach the 2% / 5% target. The sparse supplements add 269.57 MB (6666) and 272.07 MB (6666b) of compressed disk storage, in addition to the base tables. The measured one-million-move incremental lookup time was 0.129 s without and 0.278 s with zero-aware lookup, before the block directory optimization. The new block lookup passed an independent local 4-tile test over 6,375,600 abstract states; its 6-tile performance is being evaluated on the external suite.

[Summary CSV](../../benchmarks/zero_aware_summary.csv) · [Per-case lengths](../../benchmarks/zero_aware_full.csv)

## PDB storage

| Partition | Raw | Compressed |
| --- | ---: | ---: |
| 444444 | 1.82 MB | 27.84 KB |
| 55554 | 25.81 MB | 533.00 KB |
| 6666 | 510.05 MB | 15.62 MB |

6666 uses 127,512,000 entries per group. The maximum MD residual is 5 for all four groups; three selected 3-bit bit-plane encoding and one selected byte encoding after gzip comparison. [Generation and compression metrics](../../benchmarks/6666_compression.csv).

## Incremental evaluation

CI results from the same 6666 run, one million legal moves:

| Partition | Full recomputation | Incremental | Speedup |
| --- | ---: | ---: | ---: |
| 55554 | 0.254 s | 0.112 s | 2.27× |
| 6666 | 0.296 s | 0.133 s | 2.22× |

## Tile-group split Walking Distance (2026-12-08)

User proposal: sum horizontal/vertical WD for disjoint 12+12 or 8+8+8 tile subsets. Previously only full 5x5 WD was implemented. Group tiles are counted by goal-axis coordinate, outsiders anonymous, blank axis explicit. Unit cost for a tracked tile crossing, zero for outsider crossing; perpendicular moves free. Exact 0-1 BFS. Projecting any full WD path onto groups preserves total cost, so MD <= split sum <= full WD. The additive tile cost partition is admissible and consistent. Mixed-radix composition index; invalid slots 255, settled high bit, distance <127. Dense payload 44,077,950 bytes for 12+12, 1,359,425 for 8+8+8, full shared table 65,650,495; excludes index/queue. Full table is shared across axes, split needs different goal distributions.

Local C++20 GCC14.2.0 -O3 -Wall -Wextra -Werror, AMD EPYC 9V74 Linux6.18.64 single unpinned process, wall2.61s RSS60816KiB exit0. Depth12 exact 42272, 141084 directed edges passed. Uniform10000 parity-corrected seed241208 (unknown optimum): MD75.9616 LC78.6688 split12 76.6458 split8 76.0788, improvements over MD3288/579, over LC780/94. Korf partial25 from completed 30s shards, MD77.16 LC79.8 split12 78.12 split8 77.16, zero reference violations. [CSV](../../benchmarks/split_wd_pilot.csv), [table counts](../../benchmarks/split_wd_tables.csv). Local /mnt/data/split-wd/pilot.cpp and test.log, completed. Initial warning fixed, Werror passes. Reproduce g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/split_wd_pilot.cpp -o /tmp/splitwd && /usr/bin/time -v /tmp/splitwd benchmarks/korf50.txt (full Korf50 measured in new CI).

New hybrid: union two existing 6666 groups A,B and compute max(PDB(A)+PDB(B), WD_x(A∪B)+WD_y(A∪B)). Sum with complementary pair, max over three pairings and transpose. Each pair charges disjoint actual tile moves, hence admissible; may beat simple max(PDB,full WD). [Audit workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-split-wd.yml): full WD generation, actual 6666 and hybrid comparison, depth12 exact/edge consistency, Korf50/OwnUniform100, RSS. Integration and actual PDB audit pending, default unchanged. Proceed to paired 30s search only with meaningful gain; preserve in-flight baseline/portfolio/learned ranking.

### Completed actual 6666 fusion audit

[Run 47950138034](https://github.com/Neogr1/24-Puzzle/actions/runs/47950138034), commit 37fa057f, artifact 16118563807 SHA256 verified 757191a77007d5171e787e3188a870c29b30f00947274ac68d88fdce65e73b94. Full WD 65,650,495 states, max axis distance70, wall8.46s, RSS91152KiB, index4662360 bytes. Six pair WD tables total dense slots135493400; audit wall22.10s/RSS1008280KiB (generation and PDB loading included, no search records), AMD EPYC7763 Ubuntu26.04.1 single pinned CPU, artifact environment. Depth12 exact42272/edges141084 passed. Korf50 MD75.50 LC78.14 split12 76.18 split8 75.50; full WD77.34, PDB81.50, max(PDB,full WD)81.54, hybrid81.54. OwnUniform100 split12 76.52 split8 76.10 full78.18 PDB81.84 max82.02 hybrid82.04. Simple full WD max improves 8/150 roots, hybrid9/150, hybrid over full max only1/150. Split12 alone stronger than PDB1/150, split8 0. [CSV](../../benchmarks/split_wd_pdb_summary.csv). No search comparison; preserve default and defer pair hybrid.

## Ordered directional PDB pilot (2026-12-08)

Track relative order of six selected tiles within each row, row lengths and blank row. Free perpendicular moves preserve row order. A vertical tracked transfer inserts at any position in adjacent row (cost1); outsider transfer costs0. Each actual move projects to an abstract edge. Exact 0-1 BFS, disjoint additive tile groups, max across partitions per axis then sum across axes; admissible. Two 6666 partitions (original and consecutive), transpose, share tables by goal row lengths. 8 tables/5904000 bytes/5788800 reached, generation0.259s. Local C++20 GCC -O3 -Wall -Wextra -Werror, single process 0.56s/RSS18284KiB; depth12 42272/141084 edges pass. Uniform10000 MD75.9616 LC78.6688 ordered77.988 mix78.6702; 7 states improve LC by2, unknown optima. [CSV](../../benchmarks/ordered_direction_pilot.csv), [source](../../tests/ordered_direction_pilot.cpp). Committed pilot drops one unused LC function from local source. No actual 6666 PDB comparison; defer this weak configuration, default unchanged.

## Disjoint PDB and LC residual fusion (2026-12-08)

Actual per-tile move count c_t is >= Manhattan m_t. For a disjoint subset C of existing PDB groups, sum their residuals PDB(G)-MD(G), then add restricted row/column LIS conflict residual using only tiles outside C. h=MD+max_C(sum residual(C)+LC_residual(complement C)). Enumerate nonmaximal and empty covers as well as maximal ones; disjoint per-tile move costs preserve admissibility. Exact zero-aware additive patterns and restricted LC are consistent under their assigned tile costs. 8-puzzle two-tile four-group partition and transpose, 47 covers, exact181440/edges483840, LC15.119, baseline max15.6832, dynamic15.711, fusion15.7913; 9764/7286 improvements, max+4, zero violations. Local GCC C++20 -O3 -Wall -Wextra -Werror, wall1.02s RSS25876KiB. [CSV](../../benchmarks/line_fusion_8puzzle.csv). [Actual 6666 audit](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-line-fusion.yml) depth12/Korf50/OwnUniform100/uniform10000, dynamic/fusion strength, timing and edge consistency. No solver integration yet.

### Actual PDB audit and incremental fusion (2026-12-08)

Run 47987621497, artifact16135980334 SHA256 d8dbe01aa1a475cdc9f2878e65b3b7ae1bccb725d285cdfc3ed0b5e1663075ca verified locally. 47 covers vs 10 maximal. exact12 42272/141084 edges pass. Korf50 baseline/dynamic/fusion 81.50/81.70/81.86, gains9/4; OwnUniform100 81.84/81.90/82.18 gains17/14; uniform10000 81.9406/82.088/82.3398 gains1943/1233 max+6, full evaluation 0.0211014 vs 0.0513994s (includes reference checks). Audit wall12.77s RSS939504KiB; [CSV](../../benchmarks/line_fusion_pdb_audit.csv).

Same 47 disjoint covers. Precompute 32 exclusion masks ×7776 line codes (248832 bytes), skip nonconflicting lines, calculate cover subset sums once, skip restricted LC when sum+LC<=best. Reuse existing LineCodes and eight group residuals, two PDB lookups per move (baseline may lazily skip one). Local C++20 GCC -O3 -Wall -Wextra -Werror synthetic100000 (permutations/goal walks, artificial even residuals, NOT actual PDB), reference 0.813074s vs fast 0.00858182s, all equal checksum3406322, wall0.87s RSS20264KiB. Fast timing uses preencoded lines; both exclude PDB lookup; not a solver speedup. [CSV](../../benchmarks/fast_line_fusion_micro.csv). Committed version adds group validation. [Paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-fusion-30s.yml) gated8M baseline vs --line-fusion, 160 Korf50/Stress30 searches, shard0 full/after/move/undo oracle and 1M heuristic benchmark. Integration and search results pending. Keep capacity 47987621365 running, default unchanged.

### Completed Fast Fusion / exact lazy maximizing covers (2026-12-08)

Run47990367080 artifact16138848062 SHA256 415f6a4881733287608c2dd93f9218602f85b5e49b213cbd17441bb9f1305c25 verified; replay160/160, paired boards/refs/bounds checked. Korf50 baseline/fusion mean extra1.56/1.56, exact23/21, worst6/4, W/T/L4/40/6, mean expanded24237958.66/18444671.94, RSS701.297/722.441MiB. Stress30 mean100.3667/100.1667, W/T/L4/25/1, unknown optima. Full/after/move/undo exact42272/141084 edges and random31998 edges passed. 1M full0.549999/0.726505s, incremental0.150854/0.244859s, checksum82092146/82489524. No general adoption.
[CSV](../../benchmarks/fast_fusion_30s_summary.csv). Each fixed cover's total MD+PDB residual+restricted LC is consistent with MD parity. Nonmaximal parent values <=H-2 can reach at most H-1 in a child; only maximizing parent covers can produce H+1. If any increases by one, exact child H+1, otherwise H-1. For a covered tile only its orientation group's residual changes, complement LC unchanged; for uncovered tile only changed lines' restricted LC deltas are needed. Lazy callback at most once per orientation, stop on +1. Invalidate prepared cache on reset/move. Opt-in --line-fusion --fusion-winners changes after only, not full or move/value. Local GCC C++20 -O3 -Wall -Wextra -Werror synthetic100000 parents/317335 edges, artificial residuals respecting parity and ±1 group distance changes, mean winners1.41406 of47, group callbacks299549 vs634670 (52.80% fewer), reference0.0297491s vs lazy0.0278658s incl prepare, excludes actual PDB, checksum10840545, zero mismatches, wall0.21s RSS49024KiB. [CSV](../../benchmarks/fusion_winners_micro.csv). [240-search paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fusion-winners-30s.yml) 8M baseline/fast fusion/winners Korf50/Stress30 30s, all --branch-stats, actual PDB oracle and separately timed reset+sibling after 20×uniform10000. Integration and search results pending. Preserve 8/16M full run47991932737 and runtime defaults.

### Completed Lazy Fusion search (2026-12-08)

Run 47997075466, artifact 16141196392 SHA256 86d9199f34e801f96056ac7cef3eac7b5c8d2a5b8dce4f90fa70f73ddec239a4 locally verified. Replay240/240, paired boards/reference/lower and branch accounting. Korf50 baseline/fusion/winners exact23/20/20, mean extra1.52/1.60/1.60, worst6/4/4, W/T/L fusion and winners3/41/6; Stress30 mean100.433/100.167/100.167, W/T/L4/26/0 both, unknown optima. Actual full/after/move/undo exact edges141084 plus random31998 passed, timed reset+all siblings 200000 parents/639960 edges fusion0.569601s vs winners0.473797s (16.82% less), same checksum52747740. Separate 1M heuristic baseline full0.579468s, incremental0.161576s, fusion0.759149/0.264424s; not a winners measurement.
[CSV](../../benchmarks/fusion_winners_30s_summary.csv). No standalone adoption; test once with reserved16M because it computes identical fusion bounds more cheaply. Preserve 16M recommendation and runtime defaults.

## Tile-detour integer closure (2026-12-09)

Let x_t=(actual tile moves-MD_t)/2. PDB group residual pairs imply sum_{t in G}x_t >= r_G. For each row/column inversion graph, every solution must remove at least one endpoint of each inversion from its goal row/column at some point. Enumerate inclusion-minimal vertex covers of each active line (not only minimum-cardinality covers); a selected tile incurs one forced extra pair on that axis, row and column charged separately. Given a fixed selection of line covers, deduct forced pairs from both regular and transpose group demands; minimize additional pairs on the bipartite group-intersection graph, with one edge per available tile and nonnegative integral edge multiplicity. The incidence matrix of a bipartite graph is totally unimodular; the dual extreme points are independent-set indicator vectors (all vertices incident to an edge, vertex constraints nonnegative), hence the exact residual optimum is the maximum sum of remaining positive demands over disjoint groups. Minimize forced+remaining over the line-cover choices. Any real path satisfies one of these choices, so admissible. This retains all scalar nonoverlapping PDB/LC fusion lower bounds. No claim that the relaxation equals actual optimum. For the exact uncapped value, the consistency intuition is that a move toward goal reduces MD by 1 and does not relax parent constraints when extending a child solution; a move away increases MD by1 and adds at most one extra pair to the moved tile in the parent, covering any parent-only conflict and group residual increment. The exact small-graph edge test below verifies consistency empirically; no capped consistency guarantee.

Local GCC14.2 C++20 -O3 -Wall -Wextra -Werror, independent 0-1 BFS blank-aware four-tile PDBs (two 4+4 partitions, masks {0,1,2,3}/{4,5,6,7} and {0,3,6,1}/{2,4,5,7}) and complete exact 8-puzzle BFS. 181440 states, 483840 directed edges, zero admissibility/consistency violations, mean base/fusion19.7842, closure19.7854, 114 gains over both, max gain2, mean choices1.69896/max24. Evaluation0.174712s, total wall0.33s RSS19156KiB. [CSV](../../benchmarks/detour_closure_exact8.csv). This specific partition pair yielded no ordinary fusion gain and is not the earlier fusion study's partition selection. New audit code limits cover choices to65536 and marks skipped cases (use fusion for reporting only; do not treat fallback as consistent). Local exact test used no cap and never exceeded24 choices; actual capped integration pending CI. [Actual 6666 PDB audit](https://github.com/Neogr1/24-Puzzle/actions/workflows/detour-closure-audit.yml) independent exact12 42272 states/141084 edges, Korf50/OwnUniform100 and frozen uniform10000; report baseline, fusion, closure-or-fusion, gains over fusion, skipped cases, cover choices, combined audit time; no DeepCubeA496 tuning, no search integration. Audit timings include feature extraction and fusion reference, not isolated closure latency. Gain is small in 8-puzzle, wait for 5x5 audit to decide. Existing hard-rank pilot remains active and research recommendation unchanged.

## Completed actual detour closure audit (2026-12-09)

Run48095060956 artifact16182158795 SHA256 dd1dd8e4234761fbd863b29003ac5ab95bd588081a2a6f40c906f2f66f3dfa77 verified in local container. [CSV](../../benchmarks/detour_closure_pdb_audit.csv). Exact12 42272 states, closure gain over fusion4; 141084 directed edges passed, skipped0. Korf50 baseline/fusion/closure81.5/81.86/81.9 (one gain over fusion); OwnUniform100 81.84/82.18/82.24 (three gains); uniform10000 81.9406/82.3398/82.3852 (227 gains, all +2), max choices96, skipped0 across all cohorts. Uniform combined audit0.0580053s vs baseline0.0217411s (includes feature extraction and fusion reference; not isolated closure cost). Entire audit18.09s wall RSS630284KiB. Exact8 reproduced 114 gains, 181440 states/483840 edges. Modest incremental benefit; defer search integration, no quality promotion. Capped fallback consistency not established.
