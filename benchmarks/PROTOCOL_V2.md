# Benchmark protocol v2

## Objective
Develop an independent CPU-first 24-puzzle solver that improves on the published DeepCubeA quality/speed trade-off. DeepCubeA is a comparison target, not an imported heuristic or model. Old Korf50 mean 2% / P95 5% is a development milestone, not the final target.

| Published reference | Mean length | Exact-length rate | Worst extra moves | Mean search seconds |
| --- | ---: | ---: | ---: | ---: |
| PDB optimum | 89.41 | 100% | 0 | 4239.54 |
| DeepCubeA (2019) | 89.49 | 96.98% | 6 | 19.33 |
| DeepCubeA2 (2021) | 89.41 | 100% | 0 | 145.03 |

Source: [Agostinelli et al. 2021, Table 1](https://royf.org/pub/pdf/Agostinelli2021Admissible.pdf), [2019 article](https://doi.org/10.1038/s42256-019-0070-z). Published times are historical, not controlled head-to-head timings. Reported average lengths are rounded; 0.08 is the difference between rounded averages, not an exact mean relative error.

| Gate on full reference corpus | Competitive | Final |
| --- | ---: | ---: |
| Solved and replay-valid | 100% | 100% |
| Exact length (empirical, not necessarily proof) | >=97% | >=99% |
| Mean extra moves | <=0.08 | <=0.02 |
| Worst extra moves | <=4 | <=2 |
| Mean search seconds | <=10 | <=5 |

The final gate is a quality-speed target, not superiority over A2 in exactness; parity with A2 exactness requires 100% exact length. A separate certification goal is 100% proven optimal. To assert a controlled speed advantage, rerun both solvers on identical boards on the same documented hardware, with explicit CPU/GPU resources, cold/warm loading and memory limits. A measured speed advantage should exceed 2x with comparable quality and be robust across repeated runs; do not infer statistical significance from published aggregate values.

## Quality-first research phase (2026-12-08)

The temporary development limit is **30 seconds per input**, excluding PDB loading; record actual search latency and end-to-end overhead separately. Keep the single-CPU and 2 GiB process RSS targets. Phase A first requires the existing competitive quality gate (100% valid coverage, >=97% exact length, mean extra <=0.08, worst <=4), then the final quality gate (>=99%, <=0.02, <=2) under 30 seconds. The historical competitive <=10s timing criterion is NOT relaxed for any claim of competitive speed; Phase A only relaxes the development time constraint. Phase B begins after a frozen candidate demonstrates quality and robustness on repeated paired runs and independent hard inputs. Measure quality curves at 30/20/15/10/7/5s and reduce time without losing final quality. The final mean <=5s goal and controlled same-hardware comparison are unchanged.

On 496 boards, all path-length differences are even. With mean extra <=0.02 and worst extra <=2, the total extra must be <=8, allowing at most four nonoptimal boards (>=492/496 exact). Keep empirical exact length distinct from certification.

The 30s calibration baseline is separately recorded; do not overwrite the historical 10s CSV or tune individual public reference boards. [Frozen 30s baseline](../.github/workflows/benchmark-quality-30s.yml) evaluates the same champion on DeepCubeA496, Korf50 and OwnUniform100. [30s paired development pilot](../.github/workflows/benchmark-portfolio-30s.yml) compares direct5M, gated5M, gated8M and epoch8M on Korf50 and Stress30. The 5/10s pilot already running is historical; do not cancel or relabel it. Compare candidates only at matched budgets. Record P95 and worst extra moves, failures, proof rate, memory and restart counts; on unknown-optimum corpora report path length and certified gap, not exact-length rates.

## Corpus roles

- Korf50: repeatedly reused development set. Useful for hard cases, not independent evidence of generalization. Keep the historical metric for continuity.
- Stress30: reused development uniform set with unknown optima.
- DeepCubeA496: pinned public corpus (496 reference paths, 89.41129 mean reference distance). The paper describes 500 initial states; 496 are available in this reference file. Treat the verified 496 as the explicitly identified comparison set; do not silently assert exact correspondence to any missing four. The 100-case subset was already evaluated; 396 reserve cases had not been used for tuning before this protocol. Freeze the current champion and measure the full set once as the baseline, then avoid per-case reserve-driven tuning; the reserve ceases to be a wholly untouched holdout once evaluated. Full-set and subset numbers are not independent samples.
- OwnUniform100: fixed new solvable boards, reproducible seed and rejection-sampled Fisher-Yates, parity corrected by swapping labels 0 and 1. Not selected for difficulty or successful solutions. Unknown optimal lengths, so report actual path length, solved rate, admissible error upper bound, certified exact count, tail time; never call best-observed length optimal. Use separate future fixed seeds for fresh release tests.
- Future OwnExact: preselect independent random-walk/near-hard inputs before long exact IDA* verification. Record unresolved cases and cost of labelling; do not cherry-pick solved cases as representative. Reference labels never enter the search engine.

## Procedure

1. Freeze flags, commit, corpus hash and time/memory budget before running. Every valid path independently replayed. No missing cases. Failed inputs fail gate; solved-only quality summaries must be accompanied by coverage.
2. Compare same boards and budgets, keep single pinned CPU per process, record CPU/compiler/commit. Historical benchmarks at 5, 10, 20 seconds show the quality curve; 30 seconds is the temporary quality-first development default, 5 seconds remains the final target. For release acceptance repeat at least three times on the same hardware, counterbalance candidate order, report per-case paired improvements and confidence intervals across boards (and run-to-run spread). Current baseline workflow is one measurement, not a significance test.
3. Report exact length rate separately from proof rate, mean/P95/worst excess moves, relative error, mean/P50/P95/P99/max search latency, timeout count, expansions, restart/reclaim counts, difficulty strata by reference length. Record RSS and end-to-end process time; process wall includes one PDB load plus all searches in that shard, so wall minus total search time is an overhead estimate, not per-board cold start. PDB generation time, disk footprint, loading and resource budgets must be disclosed separately for cross-model comparisons.
4. Track memory in MiB rather than record count alone. Initial resource target single CPU, <=2 GiB process peak RSS; report PDB build resources separately. Do not hide memory or time regressions. Node counts are diagnostic: different solvers count nodes differently.
5. Adopt a candidate only if it improves paired development quality without regression in solution validity/coverage and improves or preserves robustness; run release comparison after freezing candidate. Repeatedly selecting the minimum among noisy runs is not a scientific comparison. The web recommendation remains a historical convenience until repeated benchmark selection is implemented.

## Executed baseline workflow
[Quality v2](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-quality-v2.yml) measures the frozen Grouped OPEN single 6666 champion (5M records, no fingerprint/reclaim) on DeepCubeA496 and OwnUniform100 at 10 seconds, and Korf50 at 5/10/20 seconds. All outputs include validated paths and machine-readable metrics. This is 746 searches. New reclamation/index experiments are evaluated separately, using Korf50 and Stress30.

### Execution environment record
The completed Quality-v2 baseline used six CPU models across 20 GitHub-hosted x86_64 VM shards; single-thread pinned, GCC 15.2.0. See [environment CSV](quality_v2_environment.csv) and README. New experiments should save `bash tools/capture_benchmark_env.sh` alongside per-case CSV and resource measurements. CPU affinity does not make heterogeneous hosts equivalent. Compare modes paired within each shard and retain hardware-stratified results.

## Forward branching metrics (2026-12-08)

Use --branch-stats for adaptive workspace comparisons. For each completed forward expansion count legal degree, immediate inverse edge, dominated duplicate (existing g<=child g), incumbent-bound rejection after duplicate check, newly discovered state enqueued, and better-g state enqueued (including OPEN replacement and closed reopen). The mutually exclusive accounting identity is legal = inverse + duplicate + bound + fresh + better. Count repeat expansions across restarts, not distinct boards. Root insertions, stale/upper-pruned pops, proof-only recursion and auxiliary search expansions are excluded. Record pre-first-incumbent and post-incumbent separately. Report sum(count)/sum(expanded), not a mean of per-case ratios; legal / expanded, generated=(legal-inverse)/expanded, enqueued=(fresh+better)/expanded, and duplicate/bound fractions of noninverse edges. Zero denominators and historical missing counters are null. Uniform blank position yields legal mean 3.2 and noninverse mean 2.2 for nonroot expansions, not measured search means. Smaller enqueued branching factor does not itself prove better quality or speed; compare paths, proof, wall, RSS, expansions, budget, profiling overhead. Not the conventional effective branching factor computed from tree size and solution depth. Scope is completed forward AnytimeWorkspace expansions only. Do not mix profiled and unprofiled cases within a mode.

## Explicit resource diagnostics (2026-12-08)

Preserve historical over_budget = count(seconds > budget + 0.25). Also report over_budget_strict = count(seconds > budget), over_budget_250ms, max_overrun_seconds, and total expanded / total measured search seconds. The 250ms tolerance is a reporting convention, not a hard deadline guarantee. Report max process peak RSS across complete shard .time files; missing shard resource data does not pass the resource gate. New Phase A quality-only intermediate/final fields apply 97%/.08/4 and 99%/.02/2 respectively with full solved coverage and known references, independently of latency. Phase A combined gates additionally require exactly 30s budget, <=2GiB measured peak RSS and zero >250ms overruns; strict overruns are reported separately. Historical competitive/final gates retain the original <=10s/<=5s mean time rules. No speed-first promotion. Unknown optimum corpora cannot pass exact-length quality gates. Profiling overhead pilot compares same frozen packed32M configuration with --branch-stats off/on at 30s Korf50, five shards, order counterbalanced, max parallel 2. Timing-based policies can yield different paths even with identical algorithms, so report quality/throughput, not pure instruction overhead. No new default change.
