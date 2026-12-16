# Successor coverage at an equal-h beam cutoff

2026-12-16. Independent exploratory branch from eed83e5. Production Rev8 is unchanged.

## Completed previous experiment

[Run 49784774739](https://github.com/Neogr1/24-Puzzle/actions/runs/49784774739) finished at 20:41:59 KST (summary job 153389176956, artifact 16994052291). All 450 solves completed. Final W/T/L versus Rev8: 0/150/0 for both RevLook1 and RevLook2. Korf50 exact 34/50, mean extra .720, worst 4 for every mode; Own100 mean 102.280 (optima unknown) for every mode. RevLook1 performed 5,436,428 incremental look evaluations and 456,727 swaps, 5.6436 s aggregate measured look time; RevLook2 18,395,226 evaluations, 524,708 swaps, 7.2764 s. Korf beam-stage W/T/L 1/48/1 for both (net -2 moves); Own100 all ties. Ordinary audit checks passed; no independent artifact replay. Do not promote.

## Hypothesis: marginal successor coverage

At a partial equal-h cutoff, individual lookahead ranks can select different parent states whose promising successor states overlap. Measure distinct exact child keys rather than only the number of individually favorable moves. Select a fixed number of boundary candidates, preferring the minimum legal non-backtracking child h first, then the count of best-h child states not already covered by retained candidates, then the count of best-h children and the original deterministic tiebreaker. The pilot initializes coverage from fixed retained parents with child h <= cutoff h-1 and extends it with selected boundary parents' best children. It is rank-only; no change to admissible bounds, no use of teacher labels in ranking, and no claims of complete search. The fixed coverage initialization deliberately excludes higher-h children. A full implementation would need cheap bounded buckets and exact keys, not quadratic rescoring over a wide frontier.

## Executed independent proxy

`python tools/research_successor_coverage_8p.py --count 500 --seed 20261216`
`python tools/research_successor_coverage_8p.py --count 1000 --seed 20261217`

Local Python, exhaustive exact BFS oracle over all 181,440 reachable 8-puzzle boards; two blank-aware additive four-tile PDBs, 15,120 abstract states each, built by 0-1 BFS. All 181,440 h <= exact-distance checks and all directed-edge consistency checks passed. Sample uniformly without replacement among states with exact distance >=20, separately per seed (samples may overlap; not a disjoint holdout). Widths 4/8/16; equal-width, identical initial board and deterministic hash seed per arm, per-layer exact dedup, exclude the chosen incoming inverse. Cap 50 moves; unsolved scored as 52 for capped mean and W/T/L (not a real solution). This is not an equal-runtime benchmark; no full path witness exported; legal graph transitions construct the layers. Baseline simplified h+salt, not Rev8. Look ranks by best child h then count of decreasing moves. Coverage is greedily chosen within the entire equal-h cutoff band. No 24-puzzle production solver or 6666 PDB used.

| Seed / N | Width | Base exact | Look exact | Coverage exact | Base capped extra | Look capped extra | Coverage capped extra |
|---|---:|---:|---:|---:|---:|---:|---:|
| 20261216 / 500 | 4 | 280 | 338 | 342 | 3.066 | 1.854 | 2.094 |
| | 8 | 402 | 437 | 436 | .824 | .380 | .408 |
| | 16 | 473 | 489 | 491 | .148 | .048 | .040 |
| 20261217 / 1000 | 4 | 561 | 664 | 668 | 3.489 | 1.898 | 1.978 |
| | 8 | 807 | 891 | 892 | .833 | .318 | .344 |
| | 16 | 957 | 983 | 986 | .112 | .040 | .036 |

Solved counts (base/look/coverage): seed16 width4 492/498/494; width8 and16 all500. Seed17 width4 970/994/993; width8 999/1000/1000; width16 all1000. Total 13,500 mode-width solves across the two samples; elapsed for the two entire scripts 5.182 and 8.535 seconds on this container, not a mode timing comparison.

Coverage has a small positive signal relative to look at width16 in both samples, but worsens capped mean at widths4 and8. Look itself significantly beats the intentionally weak proxy baseline; this contrasts with the real Rev8 result. This is evidence against unconditionally selecting for child novelty. No promotion, no full 24-puzzle quality claim.

## Next decision

First measure actual overlap at core boundary on real 24-puzzle traces, separately for h-decreasing and all legal non-backtracking successors, and first-loss depth. Use actual incremental 6666 PDB and full packed keys; report overlap with fixed retained candidates and within the cutoff band. If redundancy is substantial, test bounded coverage swaps versus Rev8 and Look1 under matched 30s time/RSS, not just width. Keep all original ranking and proof code untouched unless the data justifies a candidate. Record intermediate beam gains, final W/T/L, overhead, and evaluate the 42 previously missed public boards as an explicitly selected diagnostic rather than independent validation. Otherwise stop this direction. Consider spending more search budget on the actual remaining difficult cases rather than uniformly adding heuristic computation.
