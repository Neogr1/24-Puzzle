# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

C++20 anytime solver for the 5x5 sliding puzzle. Objective: good feasible paths under time and node limits, with a separately maintained admissible lower bound.

## Build
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```
Requires a C++20 compiler and zlib development libraries. Ubuntu: install g++, cmake, zlib1g-dev. Python tools require NumPy; optional training requires PyTorch.

## Run
The board contains each tile ID 0..24 once, with 24 as blank, goal 0..24 in row-major order. Moves are blank directions. Time budget covers search, not PDB loading. Node budget limits retained search records, not bytes of RAM.

```sh
echo '0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23' | ./build/puzzle24 solve --seconds 1
./build/puzzle24 bench --count 3 --steps -1 --seed 42 --seconds 10 --nodes 1500000
```

Generate pattern files before using --pdb:
```sh
./build/puzzle24 generate --pdb 444444
./build/puzzle24 generate --pdb 55554
python -m pip install numpy
python tools/compress.py db/444444/*.bin db/55554/*.bin
./build/puzzle24 verify --pdb 444444
./build/puzzle24 verify --pdb 55554
./build/puzzle24 bench --pdb 55554 --steps -1 --count 3 --seed 42 --seconds 10 --nodes 1500000
```
The gzip archives work without raw binaries. The generator also supports 6666 and --group 0..3. That configuration requires much more generation memory and has not been generated or benchmarked in the initial experiment. The generation workflow builds four groups in parallel and benchmarks 55554 against 6666.

## Search
- Manhattan + LIS-based linear conflict; additive PDB partitions; maximum across partitions and diagonal symmetry.
- 125-bit packed board, hash-based duplicate detection, g-value reopening.
- Restarted anytime weighted A* schedule 4, 2.5, 1.7, 1.3, 1.1, 1.
- Separate unweighted f queue for lower-bound certificates; prune only against incumbent with admissible h.
- --weight 1 requests A*; --ida selects memory-bounded IDA* (weighted if requested).
- --weight 2 --first selects one first-solution pass.
- --focal K chooses from up to K eligible low-f nodes; --model PATH optionally ranks candidates with a learned score. This is a small K-Focal-inspired variant, not a reproduction of the published algorithm or batched GPU inference.
- Search may return no solution before limits; optimal=1 indicates a certificate according to this implementation. The validation command checks exact distances from an independent reverse BFS.
- PDB generator collapses zero-cost connected blank regions, stores minimum distance across blank positions, and uses dense partial-permutation ranking.
- Compression chooses smallest gzip representation among raw, absolute or exact (PDB-MD)/2 residual, byte, minimum-width or bit-plane layouts. Restored values are exact. XZ/Zstd and 1-bit zero-aware PDB are future improvements, not implemented here.

## Learned heuristic (experimental)
```sh
./build/puzzle24 dataset --count 1000 --steps 30 --seconds 1 --nodes 100000 > train.csv
python tools/train.py train.csv model.txt
./build/puzzle24 bench --pdb 55554 --focal 16 --model model.txt --weight 1.2 --count 3 --steps 40
```
The dataset labels only paths certified optimal; each suffix is also optimal. The shallow CPU MLP uses tile displacement features, is not admissible and only changes search ordering. An exploratory local training run obtained 3.57 moves MAE on a same-distribution validation split; not a test of uniform boards. No trained model is bundled; retrain using the script. A DeepCubeA-style large-scale value network and true batched learned search are not finished.

## Local benchmark
AMD EPYC 9V74, single-threaded search, seed 42, three boards per configuration. The 40/80 inputs are non-backtracking random walks, not known solution lengths; -1 denotes uniformly shuffled solvable boards. Search time excludes database loading. See benchmarks/summary.csv and uniform_10s.csv. Initial 27 trials found replay-verified solutions for every board. In the 10-second, 1.5M-node 55554 run, the three lengths were 123, 137, 130 and lower bounds 93, 97, 94. Mean time 7.17s; mean length 130. None was proved optimal. The sample is too small for general claims, and node limits can stop individual passes before the time budget. The local measurements were made on the initial implementation with the same algorithm; minor source cleanups were applied for upload and CI will rebuild.

Generated 444444 archives totaled 27,835 bytes versus 1,821,600 raw; 55554 totaled 533,004 versus 25,806,000 raw. All 11 local archives passed Python and C++ round-trip tests. Files are generated locally or by CI, not committed in this initial source upload. See benchmarks/compression.csv.

## Incremental evaluation

Each move updates Manhattan distance, only affected conflict lines, and one PDB group per partition and symmetry. A* computes children from a cached parent; IDA* updates and rolls back a single evaluator. Use `--full-heuristic` for comparison.

```sh
./build/puzzle24 validate --pdb 444444,55554 --steps 14 --count 4
./build/puzzle24 heuristic-bench --pdb 55554 --count 1000000
```

Local results: 218,893 states, 728,278 directed moves and 55 exact-distance solver cases passed. One million heuristic updates took 0.372 s (full) and 0.134 s (incremental). Across three 80-step IDA* inputs, total search time was 0.935 s vs 0.486 s with identical distances and node counts. See [benchmark results](benchmarks/incremental_search.csv) and [roadmap](ROADMAP.md).
