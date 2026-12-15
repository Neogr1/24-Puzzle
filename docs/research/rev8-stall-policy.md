# Stalled Rev8 and the width trade-off

Base: [boundary experiments](beam-boundary-policy.md), d0f3fc6. Research only. The learned policy reorders equal-h candidates during the first 40 moves of a pass. PDB lower bounds and certification are unchanged.

## 30-second trial

[GitHub run](https://github.com/Neogr1/24-Puzzle/actions/runs/49595607917), e67ffbb. Rev8 and Stall8 use identical deadlines: up to 5 seconds of Beam, up to 8 seconds for reverse search if eligible, and forward refinement with the balance. The first three passes use the original ranker. Starting on pass four, if the current incumbent has survived an odd number of consecutive passes without improvement, Stall8 switches that pass to the learned cutoff policy. A gain resets the streak. Width, diversity quota, salt and incumbent are preserved. Policy passes count starts, including a last pass stopped by the deadline. An improvement within a pass is not a causal gain over the control.

Korf50 and Fresh100, rotating paired order on 20 pinned shards. Fresh100 has unknown optima. Times depend on runner load. To reproduce stage deltas after checking out this branch:

~~~sh
gh run download 49595607917 -n rev8-stall-results -D stall-results
python3 tools/score_stall_stages.py stall-results
~~~

The stage scorer revalidates coverage, boards, final paths and bounds through score_quality. Intermediate lengths come from the recorded seed and reverse gain. Positive savings favor Stall8.

[Stage totals](../../benchmarks/rev8_stall_stages.csv). All 300 searches replayed. Stall8 started 142 policy passes on 117/150 boards. Those passes shortened incumbents on 15 boards by 42 moves in total, but the matched advantage over Rev8 was only 4 moves at Beam exit, 2 after reverse and −4 after forward refinement. Final paired W/T/L was 0/148/2. Korf exact dropped 33 to 32, mean extra rose 0.76 to 0.80 and worst remained 4. Fresh100 mean length rose 102.36 to 102.38. Nominal 30s limits had small overruns (maximum 74ms rounded up). No promotion. Prioritize gains not already captured by refinement.

## Fixed-width diagnostic

The previous study compared two passes to two passes. Here compare one wide core pass (8192) with the better of two independent 4096 passes: core plus diverse, or core plus learned diverse. Salt is identical. Each pass starts without an incumbent. Rotate the order by case ID. Compare actual expansions and the maximum number of logical beam records across serial passes. Record counts exclude PDB, auxiliary storage and reserved capacity. Equal width sums do not imply equal elapsed time.

Use the same 454 selected witnesses, zero-aware PDB and Holdout100 as the previous study. Reference paths are validated before running but are never used to rank or prune. The selected set excludes Rev8 misses. Holdout100 was evaluated previously, so neither set is a new blind test.

~~~sh
g++ -std=c++20 -O3 -Isrc tests/boundary_holdout.cpp -lz -o splitbench
grep -v '^#' benchmarks/holdout_uniform100.txt > split.txt
cat witnesses.txt >> split.txt
./splitbench db split < split.txt > split.csv
python3 tools/score_split_width.py split.csv
~~~

### Full-width 25% blend

[Results](../../benchmarks/rev8_split_width.csv). The fourth mode retains width 8192. Through depth 40 only, it combines 75% Chain cost with 25% of the learned cost after dividing by the fitted coefficient of Chain base. The rank offset of 16 keeps packed scores nonnegative and is constant within a layer. Compare against wide core, not the two-pass portfolio. Reproduce with:

~~~sh
./splitbench db blend < split.txt > blend.csv
python3 tools/score_split_width.py split.csv blend.csv
~~~

| Sample | Schedule | Mean length | Exact | Mean expansions | Max records | W/T/L |
|---|---|---:|---:|---:|---:|---|
| Holdout100 | Wide |106.52|unknown|789241|996678|—|
| Holdout100 | Split |107.06|unknown|801489|516146|2/77/21|
| Holdout100 | Learned split |106.94|unknown|802474|516146|3/79/18|
| Holdout100 | Blend25 |106.42|unknown|788256|984423|5/94/1|
| Selected454 | Wide |89.74890|245|651075|866132|—|
| Selected454 | Split |90.05727|221|661001|439970|4/387/63|
| Selected454 | Learned split |89.94273|231|661350|439970|12/390/52|
| Selected454 | Blend25 |89.70044|247|650669|866095|12/440/2|

Two narrower passes cut peak record count by roughly half but lost quality even with slightly more expansions. Keep the wide search for quality. The blend saved 32 moves across both samples in single passes. The reference implementation (f54c1ef) recomputes Manhattan and linear conflict at the boundary. The optimized implementation (d797720) caches two bytes per candidate for the early layers and reuses the downhill features. Across 554 reruns it matched length, expansion count and peak records in every case. This comparison does not establish identical path strings or an end-to-end speedup.

## Five-second trial

[GitHub run](https://github.com/Neogr1/24-Puzzle/actions/runs/49597655925), d797720. Keep Risk5 deadlines and refinement. BlendCore5 uses blended ranking on core passes only. Blend5 also uses it on diverse passes. Policy pass counters refer only to the Stall8 trigger and do not count blended passes.

All 450 solutions replayed within 5s. Paired length W/T/L is relative to Risk5.

| Mode | Korf exact | Mean extra | Korf W/T/L | Fresh mean | Fresh W/T/L | Mean seconds Korf/Fresh |
|---|---:|---:|---|---:|---|---|
| Risk5 |19/50|1.84|—|103.22|—|4.890/4.911|
| BlendCore5 |19/50|1.92|0/48/2|103.20|2/97/1|4.888/4.910|
| Blend5 |18/50|1.96|1/45/4|103.18|3/96/1|4.891/4.910|

Neither variant beats Risk5 across the two suites. Both spent two more moves in total. The single-pass signal did not transfer to the time-limited portfolio. Keep the fixed-width blend as a research candidate only. A more informative target for future training is whether a competing prefix leads to a shorter final solution after a matched refinement budget, rather than how often it matches one teacher.
