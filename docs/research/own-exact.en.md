# Own exact-distance label cohort

[Documentation](../README.md) | [한국어](own-exact.ko.md)

The next learned-ordering research requires independent exact labels, not published DeepCubeA paths or random-walk lengths masquerading as optimums. The pilot predeclares 144 roots: 40 each from non-immediately-reversing walks of 40/80/160 moves and 24 uniform solvable boards. All inputs are unique and exclude existing Korf50, DeepCubeA496 and OwnUniform100 roots. Seed 0x24eac7, manifest and SHA-256 archived before solving. Random-walk length is not solution distance. Walk strata are not uniform samples.

[Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-exact-labels.yml) runs the existing frozen Grouped OPEN solver at 30 seconds and 5M forward records per board, one pinned CPU; this is label generation, not a competitive time benchmark. Every root remains in the outcome table, including timeouts and unproven incumbents. Only solutions with a solver certificate (lower equals replay-verified length) yield exact labels; the certificate is not an independent second solver proof. Every suffix of a proven optimal path is optimal. The root split is chosen before solving (approximately 60/20/20 within each stratum). Remove states appearing in more than one split, other-split root states (including unproven roots), the goal and existing benchmark roots. Report certification coverage by stratum/split and all dropped overlap counts; the resulting labels may be biased toward easier solvable states. Do not claim uniform-board generalization from them. Do not train or tune on test labels.

Local fixture checks: generated two deterministic 144-root cohorts using empty exclusion fixtures; identical manifests and seed output. Three known shallow paths exercised exact-label extraction; overlapping suffix and goal removed, train/validation/test output 1/1/0 states. This validates preprocessing, not full 5x5 label quality. Full run still pending.

Next: measure PDB residual distribution on certified training labels, design incremental displacement / group-conflict features, and compare small CPU rankers on fixed validation split. Use nonadmissible predictions only for ordering, never pruning or proof. Freeze a candidate before test and existing competitive benchmark.

## Completed results and independent replay (2026-12-07)

[Run 47677073129](https://github.com/Neogr1/24-Puzzle/actions/runs/47677073129), artifact 15999413242, commit ee0e1030. Solved 144/144, certified 107/144; walk40/80/160/uniform certified 40/40, 40/40, 26/40, 1/24. Removed 100 cross-split states. Mean search 8.158 s, peak RSS 966.848 MiB, PDB loading excluded. Original environment and resource logs retained in artifact results/environment_*.txt and *.time.

Direct sandbox Python check completed on `/mnt/data/github-actions-artifact-15999413242.zip`: SHA256, complete manifest coverage, all 144 path replays, certificate lower/length agreement, all 4923 exported suffix labels and split disjointness. Not an independent optimality proof. Process exited; no persistent local job. [Split statistics](../../benchmarks/own_exact_split_summary.csv). Distance >=80 counts train/validation/test 11/15/0; insufficient hard-state evaluation. Residuals measured against MD only, not PDB. Next extract actual PDB features and expand independent hard cohort; do not tune on test.
