# Cross-bucket learned ordering / 교차 버킷 학습 순위 (2026-12-11)

## Partial multi-PDB evidence (540/600 solves, not final)

[Run 48678500763](https://github.com/Neogr1/24-Puzzle/actions/runs/48678500763), first nine successful shards only (shards 1–9). All nine artifact SHA-256/ZIP CRC checks, 540 path replays, exact paired identity and branch/expansion accounting passed locally. Shard0 failed apt update in first attempt; failed-job rerun accepted, now running. Korf45 and OwnUniform90 below are identical paired subsets, not comparable to full-corpus averages.

| Suite | Mode | n | Exact | Extra | Mean length | Mean s | RSS MiB | Exp/s | Enqueued/exp | W/T/L vs component |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| Korf | component |45|15|2.044444|103.222222|4.975015|782.668|865417|1.830221|0/45/0|
| Korf | direct |45|16|2.000000|103.177778|4.976280|1082.445|877333|1.831449|1/44/0|
| Korf | multi |45|14|2.222222|103.400000|4.987496|1692.848|670413|1.850826|1/41/3|
| Korf | dynamic |45|12|2.400000|103.577778|5.001907|1658.434|561897|1.861606|1/38/6|
| OwnUniform | component |90|unknown|unknown|103.877778|4.915748|807.738|864627|1.887152|0/90/0|
| OwnUniform | direct |90|unknown|unknown|103.788889|4.911459|1106.457|884191|1.889276|3/87/0|
| OwnUniform | multi |90|unknown|unknown|103.988889|4.926016|1694.949|673429|1.897387|3/80/7|
| OwnUniform | dynamic |90|unknown|unknown|103.966667|4.935684|1666.625|553622|1.912629|5/77/8|

부분 결과: Direct 소폭 개선, Multi/Dynamic은 조회 비용 및 처리량 저하로 평균 해 악화. 최종 결과 전 승격/폐기 확정 금지.

## Cross-bucket candidate

[Research branch](https://github.com/Neogr1/24-Puzzle/tree/research/cross-bucket-rank), corrected commit ab0444f3a67a675c0578160012e6b2d7ba05e873c09b03a04a4848e93343db95. New opt-in model3 compares one LIFO candidate from each of up to 8 heap-prefix buckets (NOT exact best-8 or whole OPEN) after first incumbent every 4 or16 candidate iterations. Score is existing weighted priority + current weight times frozen cheap residual model. No retraining, no extra PDB lookups for the learned score. Ignore stale/upper-pruned candidates; preserve exact g/h, best-g, lower buckets and incumbent pruning. Selected bucket applies only to next pop; arbitrary empty-bucket removal repairs binary heap in O(log B); push/reweight clear transient selection. Enable coexistence with Warm2 for model3 only; old model1/2 restrictions unchanged. Main remains unchanged until integration and quality verification.

Local standalone GCC C++20 -O3 -Wall -Wextra -Werror: Git SHA256 blob matches grouped_open.hpp f88bcfeb43319722495dfe81bd40b25e450e23354a09af4172a190b680525850 and corrected test 3700c6944f8adc71c4c38a3c6f942704bd99562f0cbc35bfbc13f5b0a6987a1a. Randomized 100000 operations PASS, 23373 nonroot selections, no missing/duplicate IDs, reference order and candidate score checks, reweights and drain. Wall .07s RSS1664KiB. First version fails strict compiler parentheses warning (locally reproduced), corrected test and new run. This is queue correctness, not full solver validation.

[Corrected run 48682914519](https://github.com/Neogr1/24-Puzzle/actions/runs/48682914519): 450 paired 5s solves, same Warm2 component32M vs cross4/cross16, Korf50+OwnUniform100, 10 shards, single pinned CPU, rotated order, existing score/replay/trace/checkpoint/paired-time tests. Initial run48682813052 uses uncorrected strict test, no valid solve results confirmed; use corrected run only. Full integration/quality pending. Do not infer improvement from synthetic selection count. Default and best 5s reference unchanged.

한글 요약: 기존 동일 버킷 tie-break 대신 heap 앞쪽 최대8개 버킷을 비교해 탐색 순서를 바꾸는 구조 연구. 전체 OPEN 정렬은 아님. 4/16회 주기로 적용, 정확 하한과 pruning에는 사용하지 않음. 단위 테스트10만 회 통과, 첫 실행 테스트 경고 수정, 수정 실행 결과 대기. Main 솔버 미변경. 큰 개선이 없으면 전역 residual OPEN/양방향 공유 frontier 및 새 추상화로 전환.

## Final results (2026-12-11 KST)

Multi-PDB completed 09:41:49 (failed shard retry succeeded), artifact 16473029256 SHA256 5c21f8638be2ef6ffa935e707a4afd8adaef22c7e0a8459343cb81b620728b0d. Cross-bucket corrected run completed 09:46:59, artifact 16472598304 SHA256 02ba716025566e502aef5e7cf5c025400fa68a801161ffa2e8534d55da2d3ce5. Both ZIP CRC and SHA256 locally checked; independent replay 1050/1050, paired identity/unique coverage, known-reference/lower/certificate, branch identities and expansion totals passed. CI summaries also succeeded. Local audit did not rerun solver. [Final CSV](../../benchmarks/multi_cross_5s_summary.csv). Korf50 component/direct/multi/dynamic exact16/18/16/13, mean extra2.04/1.96/2.16/2.44, W/T/L2/48/0,2/45/3,1/42/7. OwnUniform100 path length103.50/103.42/103.56/103.60, W/T/L3/97/0,4/89/7,6/84/10. Direct total5/145/0, modest benefit, RSS increases to1106MiB; retain conditional low-priority candidate. Multi and dynamic reject tested configurations. Cross-bucket Korf50 exact17/16/16, extra2.00/2.08/2.04, W/T/L2/44/4 and0/49/1; OwnUniform100 length103.50/103.64/103.62, W/T/L1/91/8 and0/94/6. Korf exp/s854323/687870/803411; cross4/cross16 evaluated260528776/81071239 Korf candidates and changed9714261/3856537 selections. Cost exceeds measured benefit; reject tested variants, keep branch unmerged, no further stride tuning. All 1050 solved; no >250ms overruns. Comparisons within each run only; unknown uniform optima. Warm2 component32M remains 5s research reference, app defaults unchanged.

## Symmetry-diverse search pilot

[Evaluator](../../tools/symmetry_portfolio.py) [workflow](https://github.com/Neogr1/24-Puzzle/actions/runs/48686800262), commit ec9a857fb5c2a03aabdb63fe5e7a3343e19b3c0017402a9c709e6b02aef2d143. Transform both positions and labels by main-diagonal transpose; blank and goal fixed, L/R/U/D map to U/D/L/R, exact graph automorphism preserves optimal length. The solver already uses transpose heuristic symmetry, but independent move order and tie-breaking can yield diverse trajectories. Compare orig5/trans5 and sequential orig2.49+trans2.49, half warm window1s, choose minimum and shortest path in union of exact visited path states. No reference length for selection. Merge is BFS of existing path edges, not full shared-frontier or bidirectional search. Single pinned CPU, no parallel speedup; sum actual search times plus measured same-shard merge time, nominal 20ms merge margin; strict and +250ms overruns can still occur. PDB load/process startup excluded as in existing protocol, per-process RSS in raw logs. 150 inputs x4 individual solves=600; two portfolio variants derived from half arms (not additional solver runs), rotate order, independent replay and coverage/branch/time accounting. Local basic Python transform/merge tests passed; 1050 previous paths transpose replayed, 750 existing candidate/base path pairs merged, no strict improvements over min, mean merge .275ms/max .583ms. This is not a measurement of new split portfolio; no claim of improvement. The workflow's extended aggregation is pending CI. No default/solver code changes.

## Symmetry pilot completed (2026-12-11)

Run48686800262, artifact16474732449 SHA256 4106e67253eb4cbf9b90d09189e0f9d238cbec20a9dd1ac93bb243868de5edff, finished 10:12:37 KST. Local SHA256/CRC and 600 raw solver paths plus 600 derived output paths verified, paired board/reference/coverage, branch and expansion accounting, source selection and merge budget identities passed. [CSV](../../benchmarks/symmetry_portfolio_5s_summary.csv). Korf50 orig5/trans5/min/merge exact17/16/12/12, mean extra2/2.04/2.48/2.48, W/T/L trans0/49/1, split0/40/10. OwnUniform100 length103.56/103.58/104.10/104.10, trans2/95/3, split1/73/26. Half-path differences20/50 and53/100, equal lengths47/50 and92/100. Merge improves over min0/150, measured mean merge0.223/0.217ms, max0.363ms. All solved, no >250ms overrun; Korf split mean5.015s exceeds strict 5s. Separate process peak RSS orig807.906, half677.629MiB across suites (not combined simultaneous memory). Reject transpose and split configurations; retain Warm2. Local audit not solver rerun. 
