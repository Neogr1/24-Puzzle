# Early Beam boundary policy

The model changes ordering at a partially retained h layer through depth 40. It does not affect lower bounds. Risk5 is the frozen scheduling control. Policy5 enables the learned ordering on both pass types. Dual5 enables it on diverse passes only. All use the same deadlines, weights for subsequent search and PDB. [Paired pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/49590032579) uses Korf50 and Fresh100. The previous study used Own100, so compare only within this run.

## Training

Use Rev8 30s paths from [cascade controls](https://github.com/Neogr1/24-Puzzle/actions/runs/49570945442) on Own100. These are replayed teacher preferences with unknown optimality. At width 2048 follow the teacher until its first loss. When it lies on the cutoff, sample up to twelve other equal-h states from the partitioned array, starting six positions before its end and wrapping around. This is a deterministic convenience sample, dependent on the C++ partition implementation. Competitors may also admit shortest routes. Split by initial board ID (1–80 train, 81–100 validation). Suffix states can overlap. Use a regularized logistic cost on feature differences. Inputs are Chain base score, Manhattan, linear-conflict bound, downhill degree, downhill path capped at four, and blank distance. Offset 64 is for nonnegative packing only.

On 4092 training pairs and 888 validation pairs, held-out teacher preference was 64.02% for the packed Chain comparator and 66.89% for the unquantized fit (half credit for ties). Pairs from one board are correlated. This proxy does not measure full-solver quality. A separate audit compared 84 packed incremental scores against direct recomputation.

## Reproduce

Use the [6666 PDB](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624) under db and the [prior witness export](rev-risk-budget.md). Commands assume repository root and Linux with GCC, Python, SciPy and NumPy.

~~~sh
gh run download 49570945442 -n reverse-residual-cascade-results -D teacher
python3 tools/export_boundary_teacher.py teacher/own_uniform100_30s > train.txt
g++ -std=c++20 -O3 -Isrc tests/boundary_pairs.cpp -lz -o pairs
./pairs db < train.txt > pairs.txt
python3 tools/fit_boundary.py pairs.txt
g++ -std=c++20 -O3 -Isrc tests/chain_rank_pilot.cpp -lz -o pilot
./pilot audit
g++ -std=c++20 -O3 -Isrc tests/beam_witness_trace.cpp -lz -o trace
./trace db 9 < witnesses.txt > policy.csv
./trace db 10 < witnesses.txt > mixed.csv
python3 tools/score_beam_trace.py core.csv policy.csv
python3 tools/compare_boundary_passes.py core.csv diverse.csv policy.csv mixed.csv
g++ -std=c++20 -O3 -Isrc tests/boundary_holdout.cpp -lz -o holdout
grep -v '^#' benchmarks/holdout_uniform100.txt | ./holdout db > holdout.csv
~~~

## Fixed-width experiments

[Paired pass metrics](../../benchmarks/boundary_passes.csv) and [Holdout100 metrics](../../benchmarks/boundary_holdout.csv) report the shorter of two independent passes, each starting without an incumbent. For holdout aggregation run `python3 tools/score_boundary_holdout.py holdout.csv`. Mode IDs 0–3 in holdout.csv mean core, diverse, policy, and policy with diversity, respectively.

On the prior selected 454 witnesses the single learned pass at widths 512/2048/8192 reached 67/144/244 exact vs core 69/162/245. At width 8192 it lost 232 reference paths versus 215, but found alternate optimum paths 22 times versus 6. It is a poor replacement and a more promising complement.

| Width | Core + diverse exact | Core + learned diverse exact | Total extra before → after | W/T/L |
|---|---:|---:|---:|---|
|512|71|85|1786 → 1604|73/368/13|
|2048|173|182|918 → 838|39/406/9|
|8192|249|265|506 → 454|30/419/5|

The 454-board set excludes all Rev8 misses. No inference on full 496 performance. On the separate Holdout100 set (previously used by the project, unknown optima), 400 single passes all replayed. At width 8192 mean length fell from 106.44 to 106.24 (11/87/2) at 1,578,256 vs 1,579,423 mean expansions. The change is small. Two fixed-width passes do not guarantee equal work or equal runtime.

## Initial 5s pilot

All 450 searches replayed within five seconds. Korf50 exact, mean extra, Fresh100 mean length and combined W/T/L vs Risk5:

| Mode | Exact | Extra | Fresh | W/T/L |
|---|---:|---:|---:|---|
| Risk5 |18|1.88|103.18|0/150/0|
| Policy5 |17|2.00|103.18|3/140/7|
| Dual5 |18|1.88|103.22|1/146/3|

No quality gain. The alternating schedule changes width and hash salt between passes and carries the incumbent forward. The next [paired schedule test](https://github.com/Neogr1/24-Puzzle/actions/runs/49591351508) compares Risk5 against PairBase5 and Pair5. Both new schedules start at 8192 twice, then 32768 twice, then 65536, sharing salt within each pair. They reassess time after the second pass, retain the incumbent, and use the existing reverse and forward stages. Pair5 alone applies learned scoring on diverse passes. This tests the schedule separately from the added policy. Time limits may interrupt a pair.

## Paired schedule outcome

All 450 solutions replayed within 5s. Compare only contemporaneous controls. Risk5 varied between the two runs.

| Mode | Korf exact | Mean extra | Worst extra | Fresh mean | Korf/Fresh mean s | Peak MiB |
|---|---:|---:|---:|---:|---|---:|
|Risk5|19/50|1.84|8|103.20|4.894/4.903|726.840|
|PairBase5|16/50|1.92|6|103.18|4.896/4.902|738.387|
|Pair5|16/50|1.92|6|103.10|4.895/4.905|734.379|

Comparing Pair5 to PairBase5 isolates the policy under the new schedule. Initial Beam W/T/L was 3/46/1 on Korf and 7/93/0 on Fresh, saving 24 moves overall. Final W/T/L was 0/50/0 and 4/96/0 respectively, saving 8 moves. Most of the initial advantage disappears in refinement. Comparing Pair5 to Risk5 gives 1/45/4 on Korf (+4 moves) and 6/93/1 on Fresh (−10 moves). With only four changed final lengths against PairBase5, the policy effect needs replication. No promotion. Preserve the baseline schedule and investigate using the alternate ranking only for additional, short improvement passes when progress stalls. Do not infer full 496 performance from the selected trace set.
