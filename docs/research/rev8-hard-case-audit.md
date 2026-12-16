# Rev8 hard-case audit (2026-12-17 KST)

Offline analysis of [Rev8 full public496 artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/49288509047/artifacts/16758149769) and [earlier Seed5 full public496 artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/49244378521/artifacts/16734814982). Both ZIPs downloaded and CSVs analyzed locally. Independently replayed all 1,984 archived solutions using blank tile 24 and goal 0..24; all legal and correct, matched recorded lengths and case IDs/boards/reference lengths. This validates witnesses, not independent optimality of reference labels or solver certificates. No new full solver run.

## Failure anatomy

Rev8 extra distribution 454/40/2 for 0/2/4 moves. Beam exact 367, post-reverse exact 404, final exact 454. Final misses 42: mean reference length 98.381 vs 88.582 among exact hits; mean initial seed extra 2.429 vs .396; post-reverse extra 2.333 vs .229; initial seed minus max(forward_lower,inverse_lower) 22.476 vs 16.740; mean seconds 30.035 vs 23.432. Reverse gains on misses only 4 moves total. 39 misses shared with same-run Warm2. Known-length strata <=80:0/68, 81–90:1/191, 91–100:28/203, 101+:13/34. Reference lengths used for offline diagnostic only.

## Exact witness-tube repair

Build all vertices at graph distance <=r from any vertex of a valid incumbent, or from union of Rev8 and same-run Warm2 incumbents. BFS in induced subgraph using all legal edges, exact board keys, not only edges from recorded routes. This explores all possible alternative routes staying inside that tube and includes arbitrary seams. All output paths replayed and nonincreasing. 42 selected misses x 2 arms x 8 radii (0 through 7) = 672 repairs. No shortening at any radius beyond best input. At radius7 single: 1,843,926 aggregate vertices, 4.755s local Python; union: 2,748,424 vertices, 7.250s. Extra moves across misses single88, union80 (difference entirely from original Warm2 witnesses). Runtime is offline sum over 42 boards, not end-to-end solver time. No claims about routes outside the tube. Do not integrate or increase radius blindly.

## Cross-run portfolio ceiling for recorded paths

Same-run Warm2 shorter on 4 of 42 misses, recovers 3 exact. Earlier Warm2 shorter on 8, recovers 7 exact. Earlier Seed5 shorter on 5, recovers 4 exact. Union of all four recorded output lengths recovers exactly 7 distinct misses (case 4,20,274,410,133,164,182); 16 moves saved overall, exact 461/496=92.94%, extra72/496=.14516. This is hindsight selection with up to four independent full-budget runs, not a 30-second solver result or theoretical ceiling for future restarts. The remaining 35 misses were additionally tested with tubes of all four witnesses at radii0,4,7 (105 repairs). No shortening, radius7 aggregate 2,450,947 vertices in 6.437s. Total 777 repairs, no incremental gain. 

## Observable risk vs recoverability

After initial Beam, let G=seed length - max(forward_lower,inverse_lower). Root bounds used as recorded; inverse lower availability in a deployable schedule must be checked, do not use known optimum for the trigger. Retrospective threshold table:

| G>= | selected | final misses | recovered by recorded portfolio |
|---:|---:|---:|---:|
| 18 |251|39|5|
| 20 |163|34|3|
| 22 |77|29|2|
| 24 |33|18|1|
| 26 |17|11|0|
| 28 |7|6|0|

G>=22 captures 69.0% of failures using 15.5% of cases, but only 2 of 7 portfolio recoveries. Risk and marginal value of repeating the same search are different quantities. No threshold selected for deployment; post-hoc selected benchmark, no independent holdout.

## Next experiment recommendation

Use actual core cutoff traces to measure successor overlap and whether loss occurs through multiple distinct promising prefixes converging into the same child; only if nontrivial, test bounded coverage or complementary rank selection. Also distinguish low-gap repeatable misses from high-gap structural misses; evaluate new rank or frontier strategies against fixed Rev8 under equal total time, including 35 persistent misses as selected diagnostic, separate fresh unbiased corpus for promotion. Do not claim that failure classification alone improves solving. No production modifications or new Actions jobs. Network-disabled local container prevented direct clone and full 6666 solver execution. Reproduction script: tools/research_rev8_misses.py (single/two-witness audit and portfolio; four-witness follow-up used same tube function separately).
