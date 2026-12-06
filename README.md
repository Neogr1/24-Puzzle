# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

Independent C++20 anytime solver for the 5×5 sliding puzzle. Finds short valid paths under a time and search-record budget, with an admissible lower bound. The research goal is to surpass DeepCubeA's published quality/speed trade-off; not achieved yet.

## Quick start

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

Open [http://localhost:8080](http://localhost:8080). Docker builds the solver and prepares a smaller PDB; the UI recommends the best recorded model and can generate missing PDBs. Use Quick Start if the recommended PDB is not ready. Allocate at least 8 GB to Docker for large PDB generation. The named volume retains generated data; do not run `docker compose down -v` if you want to keep it. Native execution, LAN access and troubleshooting: [usage guide](docs/guide/usage.en.md).

## Native build

Requires a C++20 compiler, CMake and zlib development library.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

CLI board uses tiles 0–23 and blank 24; moves are blank directions.

```sh
echo '0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23' | ./build/puzzle24 solve --seconds 1
```

## Current recommended model

Grouped OPEN with single 6666 zero-aware PDB, transpose symmetry, compact portfolio, fast state/lines, lower buckets and lazy direct lookup. [Download existing PDB groups](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624) or generate locally using the [guide](docs/guide/usage.en.md).

```sh
./build/puzzle24 bench --pdb 6666 --seconds 10 --nodes 5000000 --adaptive --compact --portfolio --packed-pdb --zero-aware --zero-direct --lazy-partitions --fast-state --bucket-lower --fast-lines --grouped-open --corpus benchmarks/korf50.txt --count 50
```

| Measured corpus | Solved | Exact length | Mean error / extra moves | Mean search |
| --- | ---: | ---: | ---: | ---: |
| Korf50 latest paired baseline (10 s) | 50/50 | 18/50 | 1.8353% (P95 4.3478%) | 9.859 s |
| DeepCubeA496 frozen baseline (10 s) | 496/496 | 345/496 | +0.754 moves | 8.762 s |

[Latest paired baseline](benchmarks/root_live_summary.csv) · [Frozen baseline](benchmarks/quality_v2_baseline.csv). Same recommended configuration; Korf50 is a fresh measurement, not a new algorithm. These are different runs and corpora, not a controlled head-to-head comparison. Target: ≥99% exact lengths, ≤0.02 mean extra moves, ≤2 maximum extra, ≤5 s mean, 100% solved. See [protocol](benchmarks/PROTOCOL_V2.md).

## Benchmark environment

Frozen baseline: GitHub-hosted Ubuntu Linux x86_64, 4 visible vCPU, solver pinned to one logical CPU, GCC 15.2.0, C++20 Release -O3, no GPU. Six AMD EPYC/Intel Xeon CPU models across 20 shards. Five million forward records, 967.18 MiB measured maximum process RSS on DeepCubeA496. Search time excludes PDB loading/startup. Exact OS image, CPU frequency and allocated RAM were not recorded. For reproducibility see [full environment record](docs/experiments/environment.en.md), [capture script](tools/capture_benchmark_env.sh) and [evaluation protocol](benchmarks/PROTOCOL_V2.md).

## Documentation

| Topic | Location |
| --- | --- |
| Setup, PDB generation, LAN | [Usage](docs/guide/usage.en.md) |
| Algorithms, options, validation | [Solver](docs/guide/solver.en.md) |
| Environment, quality and research results | [Experiment index](docs/README.md) |
| Raw CSV, corpora and evaluation rules | [benchmarks/](benchmarks/) |
| Current priorities | [ROADMAP](ROADMAP.md) |

Development history is maintained in topic-specific documentation, not appended to this README.
