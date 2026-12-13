# PDB Vector Diversity / Persistent Beam

## Wide research baseline

- [Width schedule pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/49129288385): Korf50 Mix3/Cap8/Cycle extra1.52/2.76/1.68, Own100 means103.10/104.02/103.12. Both smaller-width schedules rejected.
- [Wide pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/49130728294): 450 trials; Mix3/Wide/WideEarly Korf extra1.52/1.48/2.16, Own100 means103.10/103.06/103.34. Wide W/T/L3/147/0; WideEarly7/117/26. Wide increases width to65536 from pass index4, not index3.
- [Public evaluation](https://github.com/Neogr1/24-Puzzle/actions/runs/49132886461), artifact16683799356: 992 trials, Mix3/Wide exact345/363 of496, extra0.673/0.589, worst4/4, mean time5.001/5.002s, peak RSS615.977/615.941MiB; W/T/L22/473/1.
- [Warm2 paired comparison](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310), artifact16685139393: 1192 trials, public Warm2/Wide exact349/367, extra0.738/0.573, worst8/4, mean4.538/5.002s, RSS791.238/615.969MiB. Fresh100 lengths103.34/103.00, mean5.020/5.003s, RSS825.090/615.930MiB. W/T/L52/423/21 and18/78/4. All solved, CI replay passed. Fresh100 frozen before test, optima unknown; public not pristine holdout. No independent artifact replay. Wide strong candidate, production unchanged.

## New research directions from supplied discussion screenshot

1. PDB Vector Diversity: distinguish states with equal summed heuristic by distances of individual disjoint pattern groups. Example (8,12,16,20) vs (14,14,14,14) (illustrative only). Both sum56; different residual task distributions. Keep diversity without changing admissible bound.
2. Persistent Beam: preserve promising discarded prefixes and restart from them, avoiding some repeated search from root.
3. Incumbent-aware Ranking: allocate priority using current upper bound U, g+h slack, and estimated improvement probability. Future experiment; no learned labels or coefficients selected yet.
4. Inter-group interaction model: estimate bottlenecks between pattern groups (shared blank access, conflicts, boundary dependencies). Future, ranking-only unless admissibility proved.
5. PPSR: strict rewrite pilot completed with no direct gains. See [sequence refinement](sequence-refinement.md).

The screenshot rates novelty and potential qualitatively; these are hypotheses, not verified literature novelty or measured effects. Its final preference combines vector diversity and persistent beam. Lower cropped lines were not reconstructed.

## First implementation: bounded archive and sampled equal-h vector swaps

[Branch](https://github.com/Neogr1/24-Puzzle/tree/research/pdb-vector-persistent), frozen commit b394e94245085ce8eb9c324d1ea0ba781916b5c4828799babdb7939959b1d2fc, [run49137125610](https://github.com/Neogr1/24-Puzzle/actions/runs/49137125610). Four modes: Mix3Wide, VectorWide, PersistWide, VectorPersist. Korf50+Own100 x4 =600 trials, nominal5s, ten pinned CPU shards; baseline same layout, rank and width schedule. C++ ordinary rank/BFS audits and scorer replay; new modes need further audit. No production changes.

Vector mode exposes exact first-partition four group values from IncrementalHeuristic; quantizes each distance by floor(d/2). After normal beam truncation sample up to128 retained and512 discarded equal-h cutoff states, exchange at most32 sampled retained duplicate-bin states with unseen-bin candidates. Preserves cutoff/h histogram; no additional heuristic lower bound. Sample-based approximation, not full beam diversity. Exact vector evaluation resets evaluator for sampled states; cost measured.

Archive shared across core and diverse passes, stores exact board and concrete prefix of selected dropped states. From depth16 sample up to32 dropped nodes at h<=cutoff+2, save up to4 per layer if g+h<U. Capacity256, prioritize lower g+h then deeper prefix; key-based dedup remembers up to32768 accepted boards (may suppress better later prefix; intentionally exploratory). From pass index4, on even passes after first solution resume best eligible prefix if available, otherwise root; alternate root passes remain. Reconstruct prefix and verify key and h, validate full solved path. Prefix discarded from old archive after use; not full persistent OPEN, no optimality proof from beam misses or archive exhaustion. Track vector evals/swaps, archive saved/resumed/improvements, expansions, resource usage, W/T/L. This pilot tests cost and benefit separately before larger frontier, dominance replacement or depth-bucket scheduling.

## Follow-up

If positive, test fresh corpus and public496, archive size/priority, exact vector incremental extraction without reset, incumbent-aware ranking and cross-group features; compare against equal total time and same memory. If negative, isolate root-restart opportunity cost, prefix selection and diversity sampling. 10/30s budgets remain untested for Wide. Goal gates not met.

[Machine-readable summary (rounded from CI logs)](../../benchmarks/mix3_wide_summary.csv).
