# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

C++20 anytime solver for the 5×5 sliding puzzle. Finds short feasible paths under time and search-record limits, using an admissible lower bound to quantify solution quality.

## Benchmarks

### Uniform solvable boards

GitHub Actions [run 47541531730](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730), 10 identical boards, seed 42, 10 s and 1.5M search-record limit per case, diagonal symmetry, single-threaded search. Times exclude PDB loading.

| Metric | 55554 | 6666 |
| --- | ---: | ---: |
| Solved | 10/10 | 10/10 |
| Certified optimal | 1/10 | 1/10 |
| Mean solution length | 115.4 | **109.0** |
| Mean lower bound | 88.8 | **91.0** |
| Mean gap upper bound | 28.44% | **18.56%** |
| Mean search time | 3.927 s | **3.328 s** |
| Mean expanded nodes | 1,997,802 | **1,749,281** |

Gap upper bound = mean of (solution length / lower bound − 1) per board. The actual suboptimality can be smaller.

| Case | 55554 length | 6666 length | 55554 LB | 6666 LB |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 123 | 121 | 93 | 93 |
| 1 | 137 | 133 | 97 | 99 |
| 2 | 130 | 124 | 94 | 96 |
| 3 | 95 | 93 | 87 | 91 |
| 4 | 68 | 68 | 68 | 68 |
| 5 | 135 | 143 | 99 | 101 |
| 6 | 137 | 117 | 99 | 101 |
| 7 | 79 | 75 | 69 | 73 |
| 8 | 137 | 115 | 97 | 99 |
| 9 | 113 | 101 | 85 | 89 |

[Per-case metrics](benchmarks/ci_6666.csv) · [Full CI artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730/artifacts/15941931275)

### PDB storage

| Partition | Raw | Compressed |
| --- | ---: | ---: |
| 444444 | 1.82 MB | 27.84 KB |
| 55554 | 25.81 MB | 533.00 KB |
| 6666 | 510.05 MB | 15.62 MB |

6666 uses 127,512,000 entries per group. The maximum MD residual is 5 for all four groups; three selected 3-bit bit-plane encoding and one selected byte encoding after gzip comparison. [Generation and compression metrics](benchmarks/6666_compression.csv).

### Incremental evaluation

CI results from the same 6666 run, one million legal moves:

| Partition | Full recomputation | Incremental | Speedup |
| --- | ---: | ---: | ---: |
| 55554 | 0.254 s | 0.112 s | 2.27× |
| 6666 | 0.296 s | 0.133 s | 2.22× |

### Anytime workspace reuse

Local comparison, five identical uniform boards, 6666, seed 42, 2 s / 300,000 search records.

| Metric | Restart | Reuse |
| --- | ---: | ---: |
| Solved | 5/5 | 5/5 |
| Certified optimal | 1/5 | 1/5 |
| Mean solution length | **109.4** | 110.6 |
| Mean lower bound | 87.8 | 87.8 |
| Mean search time | 0.581 s | **0.534 s** |
| Mean expanded nodes | 368,724 | **352,507** |

One reused search produced a solution six moves longer; the other four matched. Restart remains the default. [Local results](benchmarks/anytime_reuse.csv) · [Comparison workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-anytime.yml).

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
The gzip archives work without raw binaries. The generator also supports 6666 and --group 0..3. Download the four 6666 artifacts from [the completed generation run](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730) and extract the gzip files into `db/6666/`, or generate them locally.

## Search
- Manhattan + LIS-based linear conflict; additive PDB partitions; maximum across partitions and diagonal symmetry.
- 125-bit packed board, hash-based duplicate detection, g-value reopening.
- Anytime weighted A* schedule 4, 2.5, 1.7, 1.3, 1.1, 1. Default: restart at each weight. `--reuse` preserves OPEN and best-g between weights, rebuilding the weighted heap; reaching the record cap triggers a restart at the next weight with the incumbent and lower bound retained.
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

## Validation and comparisons

```sh
./build/puzzle24 validate --pdb 444444,55554 --steps 14 --count 4
./build/puzzle24 heuristic-bench --pdb 6666 --count 1000000
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --restart
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --reuse
```

The independent BFS validator checks admissibility, incremental updates and exact path lengths for sampled A*, IDA* and reuse searches. The 6666 CI run covered 42,272 states and 141,084 directed moves through depth 12. The local incremental validation through depth 14 covered 218,893 states and 728,278 moves. Initial reuse validation passed through depth 12 with 444444 and 55554.

Incremental evaluation updates only affected rows, columns, and PDB groups. Use `--full-heuristic` to compare against full recomputation.

[Earlier benchmarks](benchmarks/summary.csv) · [Development roadmap](ROADMAP.md)
