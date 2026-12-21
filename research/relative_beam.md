# Relative-permutation beam (experimental)

A frozen Rev8 path often needs a global change. In ten archived public-496 solver runs (4,960 replayed paths), 18 of 42 Rev8 misses have at least one shorter witness. For each witness, match equal full states and minimize the length of the Rev8 segment replaced by a strictly shorter witness segment. Per-board minima ranged from 68 to 102, median 93. This does not exclude shorter local rewrites through unobserved states. The hindsight union has 471 exact lengths and 52 extra moves. Rev8 and Wide256 alone have 465 exact lengths and 64 extra moves. Runs differ in budget and hardware load. None of these unions is a measured solver.

## Mechanism

Inspired by Zahavi et al., [Dual Search in Permutation State Spaces](https://cdn.aaai.org/AAAI/2006/AAAI06-169.pdf), and [plan neighborhood graph search](https://cdn.aaai.org/ojs/13402/13402-40-16920-1-2-20201228.pdf). No novelty claim.

* For two boards A,B, store the permutation mapping each cell of A to the cell in B containing the same object. Retain A's blank position z separately. The target blank is b[z]. The identity permutation closes a solution. The number 24 in b is a cell index, so it need not denote the blank.
* To expand B, invert the permutation and exchange blank coordinates. A scheduled flip has zero move cost and changes the active heuristic. Expand exactly one endpoint per layer. Store physical moves per side. Concatenate the A sequence with the reversed, direction-inverted B sequence. Check by replay from the original board.
* Three of the original 6-tile rectangles map to one canonical 2x3 table by D4 symmetries. At their targets the other cells are connected. For each target hole, choose two D4 frames placing it in {12,17,18,19,22,23,24}. The other six cells of this set form a patch table, generated from the exact target blank component. The corner patch reuses the fourth 6666 group. Six new files with their zero-aware supplements suffice for arbitrary targets. Count the moves of each tile exactly once within each partition. Take the maximum over the two partitions. One move changes only one group's cost per frame, since the other groups keep the same blank component.
* The two side-specific previous moves suppress immediate undos. Layer deduplication uses full permutation and blank equality. Fixed width and history suppression make this an incomplete search. No optimality proof is inferred. Only admissible costs prune. The secondary ordering uses the other partition, Manhattan distance and downhill degree. If the bound is set to a previous solution length, only strict improvements are returned. Unseeded tests use 181 as a loose cutoff.

## Reproduction

From repo root on Linux, GNU C++20, zlib, Python 3.10+. Build puzzle24 via CMake as in README. Use a separate db directory for generation if needed. Avoid overwriting existing 6666 files. Only groups 0 and 3 are needed by this test.

~~~sh
mkdir -p db/6666
for i in 0 3; do
  ./build/puzzle24 generate --pdb 6666 --group "$i" --compact-generate --zero-aware --root db
done
g++ -O3 -march=native -std=c++20 -Isrc research/build_patch.cpp -lz -o build_patch
for i in 12 17 18 19 22 23; do ./build_patch "$i"; done
g++ -O3 -march=native -std=c++20 -Isrc research/relative_beam.cpp -lz -o rel
g++ -O3 -march=native -std=c++20 -Isrc -fopenmp research/matrix.cpp -lz -o matrix
g++ -O3 -march=native -std=c++20 -Isrc -DCOMPACT_ATLAS research/test_relative.cpp -lz -o test_small
g++ -O3 -march=native -std=c++20 -Isrc -DCOMPACT_ATLAS -fopenmp research/matrix.cpp -lz -o small
./rel
./test_small
~~~

Each matrix input line contains a case ID, strict upper bound, then 25 tile IDs with blank=24. Arguments are width followed by one or more first-flip depths with an optional /period. Zero starts in reverse. 181 stays forward. Each row is an independent single-thread search. OpenMP runs multiple rows concurrently. Output is CSV without header in the order ID, width, first, period, upper, expansions, wall seconds excluding table load, moves (empty if no improvement for these non-goal cases). Timing under concurrent load is diagnostic only.

Extract the aggregate results artifacts for GitHub Actions runs 49288509047 (R), 49784774739 (L), 49244378521 (S), 49268352541 (W), 49208710223 (G). Substitute the directory names below.

~~~sh
python research/path_audit.py R S W G
python research/frozen_inputs.py R L
OMP_NUM_THREADS=6 ./matrix 2048 181 0 8 16 32 12/12 <miss.in >initial.csv
python research/check_matrix.py miss.in initial.csv
python research/direct.py >direct.in
OMP_NUM_THREADS=4 ./small 2048 181 0 16 12/12 <direct.in >direct.csv
python research/direct.py direct.csv
~~~

The miss diagnostic selects only boards where Rev8 missed the reference length, 42 public and 16 Korf. The solver receives the Rev8 length alone, no optimal labels or path. The unseeded comparison uses all 50 Korf and 100 uniform boards with no label-based selection. Uniform optima are unknown. These are development sets.

## Follow-up matrix

Negative first-flip depths mean start on the reverse side and return to forward at the absolute depth. COMPACT_ATLAS stores the MD excess divided by two in four bits after exhaustive range checks and uses direct blank-component lookup. Use the original .bin files. The in-memory representation changes, never the bound.

~~~sh
cat miss.in own.in >extra.in
OMP_NUM_THREADS=7 ./small 8192 0 8 16 181 <extra.in >wide.csv
OMP_NUM_THREADS=6 ./small 32768 0 4 8 181 <miss.in >xl.csv
OMP_NUM_THREADS=6 ./small 8192 -4 -8 <extra.in >back.csv
python research/seed_test.py G >guard.in
OMP_NUM_THREADS=4 ./small 8192 181 0 8 <guard.in >guard.csv
python research/seed_test.py G guard.csv
python research/diagnose.py R L initial.csv wide.csv xl.csv back.csv
python research/union.py R S W G initial.csv wide.csv xl.csv back.csv
# H = aggregate results of run 49339023796
python research/holdout.py H >hold.in
OMP_NUM_THREADS=6 ./small 8192 181 0 8 <hold.in >hold.csv
python research/check_matrix.py hold.in hold.csv
# After creating all input files, validate the archived CSVs
python research/replay_relative.py
~~~

## Results and decision

Local Linux x86_64, AMD EPYC 9V74 reported by the guest, 9 visible CPUs, GCC 14.2.0, -O3 -march=native. Mixed concurrent jobs. No GPU. All statistics below use the specific runs above. The Rev8 Korf50 starting extra here was 0.72, not 0.68 as in another run.

| Strict improvements on Rev8 | Forward only | Reverse only | Flip after 8 | Any schedule at this width |
|---|---:|---:|---:|---:|
| D42, 2048 | 0 | 3 | 1 | 4 |
| D42, 8192 | 0 | 5 | 6 | 9 |
| D42, 32768 | 0 | 8 | 6 | 12 |
| K16, 2048 | 0 | 0 | 0 | 1 |
| K16, 8192 | 0 | 0 | 0 | 1 |
| K16, 32768 | 0 | 1 | 0 | 1 |

* All 12 public improvements at width 32768 are two moves each. Keeping each best result yields 466/496 exact and 64/496 mean excess, worst 4. Six cases beat every compared archived path (183,205,229,376,397,411). The union with all archives reaches 477/496. These are postprocessing portfolios, not new 30-second scores. All 42 baseline misses already used about 30 seconds each.
* All three Korf improvements use distinct settings (2048 periodic, 8192 reverse then forward at 4, 32768 pure reverse). Combined 37/50 and 0.60 extra. Uniform100 mean 102.28 to 102.24, two strict improvements. Unseeded 2048 solved 150/150 in each schedule. Korf / uniform means 106.58 / 107.74 forward, 106.38 / 107.02 reverse, 108.58 / 108.62 switch at 16, 108.06 / 109.18 periodic 12. Repeated switching is weak.
* With Guard100 as the starting path, 131 nonexact cases selected by label. At width 8192, forward alone improved zero, reverse alone improved 26, switch at 8 improved 17. Combined 35 improvements including 30 new exact lengths. The aggregate moves from 365 to 395 exact, total excess 292 to 222. This also uses extra time. The remaining 365 were already exact and cannot be strictly improved.
* Full 646-board confirmation at 2048 (reverse and switch at 8) reproduced all 116 common rows of the uncompressed miss experiment including expansions and moves. Raw atlas matrix peak RSS 2522604 KiB exceeds the production memory target. Compact confirmation peak 1707720 KiB including worker threads. Table load was 24.3 seconds on that run. Sharing tables with the production solver and timing startup separately are still required.
* BFS depth 12 covered 42,272 distinct states in both directions and 36,228 replayed shallow solves. Additional checks on 152,500 random walk states verify bound parity, Manhattan dominance, path-length upper limits, and incremental/full equality across 509,389 edges.
* G = Beam length minus max(forward lower, inverse lower). Among cross-label pairs matched at the same true optimum, misses have greater G with tie-adjusted concordance 72.47% (534 dependent pairs). Matching on Beam length yields 68.35% (406 pairs). Yet the 12 rescued cases have mean G 20.17 vs 23.40 for the other 30 misses. A high risk score alone does not select the cases where this intervention works.
* With the 8192 forward, reverse, and switch-at-8 schedules fixed, 200 additional uniform boards from run 49339023796 were checked for disjointness against all 646 development boards and each other. Reverse improved 3/100 Fresh (102.34 to 102.28) and 2/100 Holdout (104.60 to 104.56). Forward improved zero and switch-at-8 only duplicated F95. All gains were 2 moves. No true optimal lengths are assumed for uniform inputs. The sample has too few wins to establish a broad advantage at equal time.
* Archive validation checked complete trial matrices, including the repeated rows, 4,413 records and 695 returned paths. Empty strict-improvement outputs retain the original solution. Refer to benchmarks/relative_beam for raw measurements.

Next experiment: replace an existing Rev8 reverse stage with full reverse, then compare a separate switch-at-8 variant. Keep the same 30-second deadline from initial search, one CPU per solve, and count all search allocations. Freeze before evaluating on fresh boards. For 5 seconds, compare a single reverse pass with a matched forward pass inside the budget. Retain the existing web default pending those tests.
