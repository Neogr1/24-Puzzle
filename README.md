# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

Independent C++20 anytime solver for the 5×5 sliding puzzle. Finds short valid paths under a time and search-record budget, with an admissible lower bound. The research goal is to surpass DeepCubeA's published quality/speed trade-off; not achieved yet.

## Quick start

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

Open [http://localhost:8080](http://localhost:8080). Use PDB preparation to build missing tables in the persistent volume. Early 33 uses four 6666 groups and six extra blank-position tables. Use Quick Start (Linear Conflict if no PDB is ready) or prepare a PDB in the UI. Allocate at least 8 GB to Docker for large PDB generation. The named volume retains generated data; do not run `docker compose down -v` if you want to keep it. Native execution, LAN access and troubleshooting: [usage guide](docs/guide/usage.en.md).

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

## Web test model and results (2026-12-23)

Docker selects **Early 33** with a fixed five-second search budget. This CPU solver searches from both ends of the puzzle. Open the model picker to use earlier configurations. Linux builds without the relative runner and native Windows builds fall back to Warm2.

| Set | Matched | Reference |
|---|---:|---|
| Public 496 | 496/496 in each of three runs | Known optimal lengths |
| Korf 50 | 50/50 in each of three runs | Known optimal lengths |
| Uniform permutations | 227/240 | Shortest available comparison paths |
| 80 / 300 move walks | 120/120 and 119/120 | Shortest comparison or scramble paths |

Mean search times were 4.422 s on public 496 and 4.825 s on Korf, excluding table preparation and loading. Both public sets informed development. Uniform random results fall below the 99% target. A full independent 2,000-board evaluation remains pending.

[Research history in Korean](docs/research/early33.ko.md) · [Web upgrade](docs/guide/usage.en.md) · [Model 33 results](research/robust/README.md) · [Residual analysis](research/survival/README.md)

## Earlier benchmarks

The following measurements predate the model 33 integration. Compare configurations within the same run and budget.

| Configuration | Corpus / budget | Exact length | Mean extra | Worst extra | Mean search | Peak RSS |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Historical Grouped 5M | Korf50 / 10 s | 16/50 | 1.96 | 6 | 9.864 s | — |
| Warm2 32M | DeepCubeA496 / 5 s | 360/496 (72.58%) | 0.6734 | 8 | 4.528 s | 830 MiB |
| Dense32M + Reclaim20 (30 s research recommendation) | DeepCubeA496 / 30 s | 436/496 (87.90%) | 0.2581 | 6 | 22.667 s | 1375 MiB |
| Warm2 32M (30 s experimental result) | DeepCubeA496 / 30 s | 440/496 (88.71%) | 0.2379 | 4 | 22.355 s | 1379 MiB |

All rows solved all boards. The 30 s Warm2 result is better on the public reference but was not promoted because of its Korf50 regression. Do not compare different corpora or budgets as paired tests. [Web catalog result](benchmarks/grouped_open_summary.csv) · [5 s paired result](benchmarks/warm2_full_5s_summary.csv) · [30 s recommendation](benchmarks/reclaim_full_30s_summary.csv) · [30 s Warm2 experiment](benchmarks/warm2_full_stall_30s_summary.csv).

For the earlier 5 s Warm2 reference, prepare the [6666 zero-aware PDB](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624), then run:

```sh
./build/puzzle24 bench --pdb 6666 --seconds 5 --nodes 32000000 --adaptive --compact --portfolio --packed-pdb --zero-aware --component-zero --lazy-partitions --fast-state --bucket-lower --fast-lines --grouped-open --post-weight 1.4 --post-weight-until 2 --reserve-records --packed-records --packed-index 2 --packed-reclaim-percent 20 --packed-reclaim-single-pass --branch-stats --corpus benchmarks/deepcubea496.txt --count 496
```

See [usage](docs/guide/usage.en.md) for PDB preparation and web limitations. Target: ≥99% exact lengths, ≤0.02 mean extra moves, ≤2 maximum extra, ≤5 s mean, 100% solved. [Evaluation protocol](benchmarks/PROTOCOL_V2.md). The target is not yet met.


### Five-second research history (2026-12-14)

Warm2 was the web default at the time. Mix3 Wide retains the initial widths 512/2048/8192/32768 and increases to 65536 from the fifth pass. [Paired comparison](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310):

| Model | Corpus | Exact length | Mean extra | Worst extra | Mean time | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Warm2 | DeepCubeA496 | 349/496 | 0.738 | 8 | 4.538s | 791.238 |
| Mix3 Wide | DeepCubeA496 | 367/496 | 0.573 | 4 | 5.002s | 615.969 |
| Warm2 | Fresh100 | unknown | unknown | unknown | 5.020s | 825.090 |
| Mix3 Wide | Fresh100 | unknown | unknown | unknown | 5.003s | 615.930 |

All solved. Wide W/T/L52/423/21 on public496 and18/78/4 on Fresh100 (mean lengths103.34 vs103.00). Fresh100 optima unknown. Wide remains a research candidate: the strict mean five-second target is slightly exceeded, and individual regressions remain. Historical Warm2 numbers are from different runs. [Research record](docs/research/vector-persistent-beam.md).

## Benchmark environment

Historical Quality-v2 frozen baseline: GitHub-hosted Ubuntu Linux x86_64, 4 visible vCPU, solver pinned to one logical CPU, GCC 15.2.0, C++20 Release -O3, no GPU. Six AMD EPYC/Intel Xeon CPU models across 20 shards. Five million forward records, 967.18 MiB measured maximum process RSS on DeepCubeA496. Search time excludes PDB loading/startup. Exact OS image, CPU frequency and allocated RAM were not recorded. For reproducibility see [full environment record](docs/experiments/environment.en.md), [capture script](tools/capture_benchmark_env.sh) and [evaluation protocol](benchmarks/PROTOCOL_V2.md).

## Documentation

| Topic | Location |
| --- | --- |
| Setup, PDB generation, LAN | [Usage](docs/guide/usage.en.md) |
| Algorithms, options, validation | [Solver](docs/guide/solver.en.md) |
| Environment, quality and research results | [Experiment index](docs/README.md) |
| Raw CSV, corpora and evaluation rules | [benchmarks/](benchmarks/) |
| Current priorities | [ROADMAP](ROADMAP.md) |

Development history is maintained in topic-specific documentation, not appended to this README.

[Detailed algorithm internals (Korean)](docs/algorithms/README.md): implemented search, heuristic and adaptive policy explanations.

PDBs stay in RAM for 10 minutes after the last PDB solve by default and are shared across compatible A*/Beam models. [Cache settings](docs/guide/usage.en.md#resident-pdb-cache).
