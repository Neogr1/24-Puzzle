# Benchmark environment

[Documentation index](../README.md) | [한국어](environment.ko.md)

## Benchmark execution environment

Quality-v2 baseline [run 47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449), commit `268000d6974d28951c4f40fc85788df8c91f532c6b850711e357489cd921781e`:

| Item | Recorded setting |
| --- | --- |
| Host | GitHub-hosted `ubuntu-latest`, x86_64 VM |
| Visible CPU | 4 vCPU, 2 virtual cores × 2 threads; solver single-thread pinned with taskset |
| CPU models (20 shards) | AMD EPYC 9V45 (6), 7763 (5), 9V74 (4); Intel Xeon 8573C (2), 8370C (1), 6975P-C (2) |
| Compiler | GCC 15.2.0 (Ubuntu 15.2.0-16ubuntu1), C++20, CMake Release, -O3 |
| GPU | Not used |
| Solver | 6666 single zero-aware, direct index, 3-bit residual, transpose, grouped weighted OPEN, fast state/lines, lazy partitions, compact portfolio |
| Budget | 5M records per search, 5/10/20 s, one process per shard and suite, one PDB load per process |
| Measured peak RSS | 967.18 MiB maximum in DeepCubeA496 / 10 s |
| PDB loading / startup | Search time excludes loading and startup; aggregate process overhead 238.74 s across 20 DeepCubeA496 processes (~11.94 s/process, not measured isolated loading) |

Actual CPU mix and compiler: [environment CSV](../../benchmarks/quality_v2_environment.csv); raw lscpu/compiler/commit outputs in the [artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449/artifacts/15996456073). Exact OS image version, allocated RAM, CPU frequency and contention were not recorded in that run; do not infer them from the CPU's physical model or the runner label. Earlier benchmarks may run on different runners. New audit captures OS/kernel, CPU affinity, available memory/cgroup limits, compiler/CMake/build flags, PDB sizes and commit via `bash tools/capture_benchmark_env.sh`. For local comparisons record hardware, power mode, OS, compiler/flags, CPU threads, solver options, corpus, PDB files, cold/warm startup, and separate search time/peak RSS. Compare on the same machine and budget, preferably at least three runs.
