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
