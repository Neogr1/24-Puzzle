# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

C++20 anytime solver for the 5×5 sliding puzzle. Finds short feasible paths under time and search-record limits, using an admissible lower bound to quantify solution quality.

## Web UI

Run the local browser interface on Windows, macOS or Linux with Docker and Compose:

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

Open [http://localhost:8080](http://localhost:8080). The image builds the C++ solver and generates the 55554 PDB. The highest-ranked measured model is selected automatically. Click **PDB preparation** to provision missing groups, or select Quick Start for a ready profile; Docker stores them in the named volume. A 6-tile zero-aware group can require substantial generation memory; allocate at least 8 GB to Docker for larger profiles, or use 55554. First build/generation and PDB loading are separate from search time. Stop with `docker compose down` (keeps the volume).

Native alternative: build the C++ binary as below, then `python web/server.py --solver build/puzzle24` (Windows multi-config builds: `python web/server.py --solver build/Release/puzzle24.exe`). Python 3.10+ standard library only. The native UI can generate missing PDBs itself.

The UI accepts 1–24 with 0 as blank, or the CLI convention. It supports random solvable boards, legal tile moves, Korf50 / DeepCubeA100 cases, solver profiles, time/record budgets, path playback and same-session result comparisons. Each request runs the native solver; PDB loading and process startup are included in the separate wall-clock metric. The native server binds to localhost by default; Docker Compose publishes the service on all IPv4 interfaces. No cloud service or trained model is required.

### Live progress and playback

The web runner reports native PDB generation layers, completed groups, file loading, runtime index construction, search time budget, expanded nodes, current incumbent and certified lower bound. PDB rank coverage is not a total completion percentage for zero-aware generation. Loading, search and verification times are displayed separately. The five-move path groups can be clicked to seek to a move; Restore returns to the original board without discarding the solution. Progress is opt-in via `--progress` on stderr; the native stdout format is unchanged.

### LAN access (Windows, Linux, macOS)

Update and recreate the web container:

```sh
git pull
docker compose up -d --build
docker compose ps
```

The existing `pdb-data` volume is preserved. Do not use `docker compose down -v` to keep generated PDBs.

On the Docker host open http://localhost:8080. On another PC or phone on the same LAN, use the host's private IPv4 address, for example http://192.168.123.111:8080. Find the active Ethernet/Wi-Fi IPv4 address with `ipconfig` (Windows), `ip -4 addr` (Linux), or System Settings → Network → active connection → TCP/IP (macOS). Do not use a Docker/WSL virtual adapter address.

On Windows, if necessary, run the following in **Administrator PowerShell** on a trusted private network:

```powershell
Get-NetConnectionProfile
New-NetFirewallRule -DisplayName "24-Puzzle LAN (TCP 8080)" -Direction Inbound -Action Allow -Protocol TCP -LocalPort 8080 -Profile Private -RemoteAddress LocalSubnet
```

The rule applies to Private networks and local subnets only. Alternatively create an inbound TCP 8080 allow rule in Windows Defender Firewall with Advanced Security, select the Private profile, and limit remote addresses to the local subnet. On Linux/macOS allow the port in the host firewall if necessary.

Test `curl http://localhost:8080/api/config` on the host and `curl http://192.168.123.111:8080/api/config` from another device. Replace the example IP as needed. The API accepts localhost and RFC 1918 private IPv4 Host headers and retains the same-origin POST check. There is no authentication: use only on trusted LANs, never forward port 8080 to the internet. To restore local-only access, change the Compose binding to `127.0.0.1:8080:8080`. Check Wi-Fi client isolation if remote access still fails.

## Benchmarks

### Benchmark execution environment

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

Actual CPU mix and compiler: [environment CSV](benchmarks/quality_v2_environment.csv); raw lscpu/compiler/commit outputs in the [artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449/artifacts/15996456073). Exact OS image version, allocated RAM, CPU frequency and contention were not recorded in that run; do not infer them from the CPU's physical model or the runner label. Earlier benchmarks may run on different runners. New audit captures OS/kernel, CPU affinity, available memory/cgroup limits, compiler/CMake/build flags, PDB sizes and commit via `bash tools/capture_benchmark_env.sh`. For local comparisons record hardware, power mode, OS, compiler/flags, CPU threads, solver options, corpus, PDB files, cold/warm startup, and separate search time/peak RSS. Compare on the same machine and budget, preferably at least three runs.

### Initial 12+12 root tracking results

[Run 47673227039](https://github.com/Neogr1/24-Puzzle/actions/runs/47673227039), 320 replay-validated searches. Korf50, 10 s / 5M records.

| Mode | Mean error | P95 error | Exact length | Exact root groups / 100 | Mean root gain | Mean setup s | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 1.993% | **4.35%** | 15/50 | - | - | - | **100.83** |
| Root10 | **1.982%** | 5.83% | **19/50** | 73 | 4.48 | 0.517 | 101.10 |
| Root30 | 2.209% | 5.88% | **19/50** | 81 | 4.80 | 1.148 | 101.37 |
| Alternate10 | 2.360% | 6.25% | 17/50 | 68 | 4.60 | 0.614 | 101.37 |

Depth-12 BFS validation passed (42,272 states, 141,084 edges, 100,000 random move attempts). Root10 exact witnesses were hit 62,487 times across Korf50; setup bounds are meaningful but path-dependent propagation loses strength away from the initial state. The same mean solution length as baseline and worse tail/stress quality do not justify adoption. Retain the Grouped OPEN champion. [CSV](benchmarks/root_pattern_summary.csv). The next retained-cache experiment tests whether initialization work can benefit off-path states.

### Completed root-eight and seven-tile base audits

[Root-eight run 47673967331](https://github.com/Neogr1/24-Puzzle/actions/runs/47673967331): all 320 paths valid. Korf50 baseline / cached 12+12 / 8+8+8 / cached 8+8+8 mean errors 1.917 / 1.947 / 1.950 / 2.143%; P95 4.44 / 5.61 / 4.35 / 6.25%; exact-length paths 16 / 18 / 16 / 16 of 50. 8+8+8 solved 149/150 projected root groups with ~0.029 s mean setup, but improved the existing root bound by only 0.08 moves. Cached 12+12 strengthened projected lower bounds 2,047,429 times yet did not improve overall quality. All variants lost on Stress30 mean length. [CSV](benchmarks/root_eight_summary.csv).

[Seven-tile audit 47674165048](https://github.com/Neogr1/24-Puzzle/actions/runs/47674165048): 6666 zero-aware / 7665 base / max combination Korf50 mean lower bounds 81.50 / 80.66 / 81.54, uniform100 81.84 / 81.06 / 81.92; incremental 1M moves 0.140677 / 0.103015 / 0.235058 s; process peak RSS 939408 / 6566628 / 7262216 KiB including load. Mixed improves only 1/50 and 4/100 roots. Both audits pass shallow BFS and incremental checks. Do not adopt the weaker base-only 7665; preserve generated archives for future exact blank-component format research. [CSV](benchmarks/seven_audit_summary.csv).

### Shared projected lower bounds (experimental)

`--root-live-cache` preserves proven propagated bounds on the ordered large-pattern projection and its exact zero-cost blank component, across different full-board paths and forward workspace restarts. Each group has a bounded 65,536-slot direct-mapped table; collisions discard data, never bypass the full key check. At expansion refresh both projected bounds; at child generation merge the moved group's bound with the shared entry, optional initialization failure cache and exact witness. Cache writes store only admissible bounds, not estimates. This does not raise an existing OPEN record in place: the new bounds affect subsequent children, not the old certificate. Track useful hits, writes, generated children whose bound exceeds the base heuristic, and total gains.

Independent local 3x3 4+4 exact projection BFS oracle (`python3 tools/check_live_root.py`): 5,520 states per group; 160,000 admissibility/parity checks on 80,000 random-walk edges passed; unbounded Python reference cache raised mean propagated sum from 6.7693 to 16.0301, with 74,816 improved steps. This is an invariant/idea check, not a measured 5x5 speed or solution-quality gain. [Paired 5x5 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-live.yml) tests baseline / initialization cache / live cache / both at equal 10 s and 5M forward records, records actual memory overhead and counts.

### Root tracking with eight-tile groups and retained failure bounds (experimental)

`--root-pattern-pdb 444444` pairs six exact zero-aware four-tile constituents into three eight-tile groups, while the main search continues to use its existing 6666 PDB. No eight-tile archive is built. Generate the small constituents once with `puzzle24 generate --pdb 444444 --zero-aware`. Unused setup time is redistributed across remaining groups. The record holds three uint8 lower bounds without increasing the 32-byte record size. `--root-cache` retains each setup search's bounded direct-mapped TT of completely exhausted thresholds. A matching ordered projection and blank-component membership certify a lower bound of failed threshold + 2 (same distance parity), even when setup timed out. No partial failure or hash-only result can strengthen the bound. This may preserve useful information off the optimal witness path. Cache hit counts and exact group counts are recorded separately. The cache retains up to 65,536 entries per group; memory is included in process RSS, but is separate from the forward record limit.

[Comparison](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-eight.yml): baseline, cached 12+12, 8+8+8, cached 8+8+8, 10% setup of the same ten-second search budget, Korf50 and Stress30 (320 searches). Auxiliary PDB loading excluded from search time, but included in process wall/RSS. No default model change before verification.

### Per-input large-pattern optimum tracking (experimental)

Unlike the per-node interaction probe, the root tracker solves each 12-tile half of the current input using an exact cost-bounded DFS over the joint occupancy graph. The two six-tile zero-aware PDBs are only lower bounds for this initial solve. Only tracked tile moves cost one; complement moves cost zero. The goal requires tracked tiles in place and the blank connected to the goal blank cell. Exhausted parity thresholds certify lower bounds; timeout never claims an optimum. Fully exhausted subproblems are cached with full key and remaining threshold. The small preparation TT is released before forward search. Exact root solution suffixes are stored as per-input witnesses.

During forward search, a packed pair of lower bounds is updated by one moved tile: unchanged group is invariant, the moved group's bound decreases by one (zero becomes one by parity). When the child projection matches an optimal suffix and its blank component, restore its exact remaining cost. This is a path-dependent admissible bound, not an exact derivative of distance; existing state-based PDB and lower-g reopen handling remain. Both group lower bounds are added, then maxed with the existing heuristic. `--root-pattern-percent 10|30 --root-pairing 0|1|2` specifies the share of the *same total search budget* and grouping. If exact setup is too expensive, only its proven lower bounds are used. Benchmark counts exact group solves, root gain, setup time/expansions, witness hits and total solution quality. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-root-pattern.yml).

Previous local-backup probe: [run 47672139334](https://github.com/Neogr1/24-Puzzle/actions/runs/47672139334), depth 1/2/3 mean gain 0.68/0.72/0.76 Korf50, 0.38/0.58/0.64 OwnUniform100; 5–12 microseconds per root query. [CSV](benchmarks/large_pattern_audit.csv). Not applied per node. The root tracking experiment is separate and closer to a per-instance large-pattern solve. 8+8+8 is a follow-up if 12+12 root solves are too expensive.

### Walking Distance result and large-pattern interaction research

[Directional audit run 47671069463](https://github.com/Neogr1/24-Puzzle/actions/runs/47671069463): complete 5x5 Walking Distance table, 65,650,495 states, maximum axis distance 70, 65,650,495 distance bytes, 4,662,360 index bytes. Build 7.411 s, peak RSS 91,396 KiB. Concrete BFS validation passed for 42,272 states, 141,084 edges and 100,000 random move attempts.

| Corpus | Mean LC | Mean WD+directional LC/inversion | Mean current PDB | Combined | Improved over PDB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Korf50 | 78.14 | 79.02 | 81.50 | 81.58 | 2/50 |
| OwnUniform100 | 78.70 | 79.84 | 81.84 | 82.12 | 11/100 |

[CSV](benchmarks/walking_audit.csv). WD is useful as a lightweight independent heuristic, but root gains over the current model are small; do not enable it on every node without a selective or incremental evaluator and a paired search benchmark.

A full 12-tile labelled PDB has P(25,12)=2,490,952,020,480,000 rank entries even before blank components. Instead, the new large-pattern interaction probe combines two existing six-tile patterns as an abstract 12-tile problem. The complement's moves are free and the blank's reachable component is collapsed. Starting from the sum of exact six-tile costs, a depth-limited Bellman backup explores each legal unit-cost move of either constituent in the joint occupancy graph. Only the moved tile's constituent rank, occupancy and Manhattan sum need updating; the other exact zero-aware value is invariant. If the base estimate is zero, return zero safely. Three 12+12 pairings of the four existing groups and their transposed views are evaluated; take their maximum, then max with the current heuristic. This is an admissible lower bound, not a fully solved 12-tile table. Larger asymmetric groupings need different constituents and are future candidates.

`large-pattern-audit` compares depths 1/2/3 on Korf50 and OwnUniform100, reporting bound gains, lookup counts and time. `large-pattern-validate` checks exact concrete BFS depths, parity, dominance and consistency including random walks. No additional PDB archives and no default solver changes. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-large-pattern.yml).

### Directional distances (research)

Takahashi's [Inversion and Walking Distance](https://michael.kim/blog/puzzle/) are useful alternatives to Manhattan distance. For width 5, a vertical move changes row-major inversions by at most 4 and a horizontal move leaves them unchanged (transpose both positions and labels for the horizontal analogue). The per-direction ceil(I/4) bound is rounded up to the required directional movement parity. Do not add it directly to MD or PDB; combine same-direction bounds by max, then add the two directions.

Root audit on the 646 recorded quality-v2 boards: directional inversion + LC improves only 2/646 over LC, by at most 2 moves, so inversion remains audit-only. [CSV](benchmarks/inversion_audit.csv). For a stronger alternative, the new WalkingTable implements exact BFS over goal-row count matrices with a blank row; the same table is queried on the transposed board for horizontal moves. A combinatorial prefix rank avoids a sparse hash table for the 65,650,495 abstract states (62.61 MiB distance payload, plus indexing). `walking-generate`, `walking-validate`, and `distance-audit --walking` are experimental commands; the normal solver and default profile remain unchanged pending root dominance and timing measurements. Four-wide regression checks 24,964 states and max axis distance 35. [Audit workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-directional.yml).


### Quality-v2 baseline and completed experiments

[Quality-v2 run 47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449): 746 replay-validated searches.

| Corpus / budget | Solved | Exact length | Certified | Mean length | Mean extra | Worst extra | Mean search s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| DeepCubeA496 / 10s | 496/496 | 345/496 | 84 | 90.165 | 0.754 | 8 | 8.762 |
| OwnUniform100 / 10s | 100/100 | unknown | 5 | 103.620 | unknown | unknown | 9.713 |
| Korf50 / 5s | 50/50 | 11/50 | 1 | 104.300 | 3.52 | 16 | 4.973 |
| Korf50 / 10s | 50/50 | 14/50 | 1 | 102.940 | 2.16 | 8 | 9.873 |
| Korf50 / 20s | 50/50 | 20/50 | 1 | 102.540 | 1.76 | 6 | 19.674 |

[CSV](benchmarks/quality_v2_baseline.csv). Public reference exact-length rate 69.56%, below the competitive gate. Historical DeepCubeA timing is not a matched hardware comparison.

Reverse pilot ([run 47667435530](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435530)): baseline 1.872%, reverse10 1.951%, reverse20 2.030% mean Korf50 error. Reverse budget is a ceiling, not fixed consumption (mean actual reverse times 0.045/0.052 s). Dynamic covers ([run 47668535344](https://github.com/Neogr1/24-Puzzle/actions/runs/47668535344)): baseline 2.032%, dynamic 2.077%, dynamic + fingerprint 2.114%; incremental evaluation 0.150436 → 0.163950 s per 1M moves. Initial bound gain 0.20 Korf50 / 0.06 OwnUniform100. Both pilots remain optional. [Reverse CSV](benchmarks/reverse_summary.csv) · [Dynamic CSV](benchmarks/dynamic_summary.csv).

Compact generation ([run 47668838239](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239)): six-tile group 0, all 127,512,000 base bytes identical; all 21,630,269 zero-aware overrides match decompressed SHA-256. Peak RSS 1,206,948 → 646,192 KiB (-46.5%), wall time 115.91 → 124.64 s. Seven-tile pilot is separate. [CSV](benchmarks/compact_generation.csv).

### Incumbent-bounded DFS results

[Run 47670024057](https://github.com/Neogr1/24-Puzzle/actions/runs/47670024057), 320 replay-validated searches (Korf50 and Stress30, 10 s / 5M records).

| Mode | Mean error | P95 error | Exact length | Mean expansions | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | **1.915%** | **4.44%** | **17/50** | 8,696,538 | **100.57** |
| Polish25 | 2.059% | 5.50% | 16/50 | 13,700,523 | 101.17 |
| Polish50 | 3.135% | 7.62% | 11/50 | 18,763,487 | 101.97 |
| Ascending50 | 3.042% | 7.62% | 12/50 | 18,912,756 | 102.17 |

All configurations solved every board. Despite more expansions, bounded DFS produced worse path quality and only 0/1/1 improvements to incumbents across Korf50 in the three polish variants. Ascending50 certified three optimal solutions versus one in the baseline, not enough to justify adoption. Keep Grouped OPEN as the recommendation. [CSV](benchmarks/polish_summary.csv).

### Incumbent-bounded DFS polish (experimental)

`--polish-percent 25|50` reserves the corresponding fraction of the same total wall budget once an incumbent exists, releases the weighted workspace, and explores the admissible bound U-2 with an incrementally updated PDB, low-h child ordering and bounded full-key transposition cache. Cache entries include incoming move and remaining budget; only exhausted subtrees are recorded. No cache hit from an unfinished search is used to prune. Exhausting a bound certifies the next parity-compatible lower bound. `--polish-ascending` instead starts at the certified lower bound. If the first solution arrives late, the unused reserved phase can shrink or disappear. Both policies preserve valid incumbent on timeout. [Paired Korf50/Stress30 experiment](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-polish.yml).


### Seven-tile base PDB built

[Successful pilot](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239), group `0_1_2_5_6_7_10`: 2,422,728,000 base distances, 4,066,649,868 expanded abstract states, 459,073,045 peak frontier records (2,295,365,225 bytes payload), 2569.03 s generation including raw write, gzip round-trip SHA-256 match. The [artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239/artifacts/15997104604) is 659,419,042 bytes including metadata and archive. This is one group, not a full partition; the runtime and memory for solving are not yet measured.

The [7665 audit](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-seven.yml) reuses the artifact, verifies the raw digest, generates remaining base groups, and measures bound dominance and full/incremental evaluation cost for original 6666 zero-aware, base 7665, and their maximum. `--base-pdb 7665` allows the mixed model without requiring nonexistent seven-tile zero-aware files. Exact shallow BFS and incremental validation are required before a full performance comparison. RSS and environment logs are collected. No change to default solver.

### Compact PDB generation and seven-tile pilot (experimental)

`--compact-generate` uses one byte of component visitation flags per ordered tile tuple, instead of a 25-bit position mask in a 32-bit integer. Free-space layouts are enumerated once per occupancy subset and indexed by a bitmap with population-count prefixes. The frontier stores the tuple and component ordinal in five bytes and consumes deque entries as it expands. For seven tiles, all 480,700 occupancy subsets have at most six free-space components. The dense distance + visited arrays require 4,845,456,000 bytes, versus 12,113,640,000 bytes for the former layout (before frontier/index overhead). The original generator remains available for smaller patterns.

The experimental 7665 partition is base-only: the current sparse zero-aware format cannot encode all seven-tile ranks. Runtime residual packing supports three or four bits, falling back to raw if needed. The [generation workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/generate-compact.yml) compares complete six-tile base and zero-aware outputs byte-for-byte, measures RSS/time, then attempts a single seven-tile base group subject to available RAM/disk and frontier limits. It does not yet claim a complete seven-tile solver or measured speed/quality gain.

### Dynamic disjoint PDB covers (experimental)

The current 6666 partition and its transposed view supply eight six-tile patterns. There are ten maximal disjoint covers: two complete four-pattern partitions and eight three-pattern covers. `--dynamic-partitions` evaluates the maximum of these additive cost partitions, adding Manhattan distance for uncovered tiles. Equivalently, add the largest sum of nonoverlapping pattern residuals to total Manhattan distance. Since each cover charges each moved tile at most once, the bound is admissible; exact zero-aware patterns also preserve consistency. No additional PDB files are required. The incremental evaluator updates only the affected pattern in each symmetry and recomputes the small cover maximum; fixed-partition lazy skips are bypassed for this mode. The option supports one or two zero-aware six-tile partitions with transpose symmetry.

[Paired experiment](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-dynamic.yml) compares the champion, dynamic covers, and dynamic covers + fingerprint on Korf50/Stress30 at 10 s / 5M records. Root-heuristic audits on Korf50 and OwnUniform100 measure actual bound gains, independently of wall-clock search noise. Full/incremental equality, dominance and depth-14 BFS checks accompany the run. New options remain experimental until results are available.


### Grouped OPEN result and new competitive objective

[Run 47664251454](https://github.com/Neogr1/24-Puzzle/actions/runs/47664251454): 320 replay-validated solutions, 10 s.

| Mode | Korf50 mean | P95 | Exact length | Mean search | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original 5M | 2.10% | 5.94% | 16/50 | 9.876 s | 100.63 |
| Grouped 5M | **1.91%** | **4.35%** | 16/50 | **9.864 s** | 100.63 |
| Grouped 8M | 2.55% | 7.55% | 16/50 | 9.873 s | 100.90 |
| Original 8M | 2.71% | 7.48% | 14/50 | 9.884 s | 101.37 |

Grouped 5M meets the former 2% / 5% milestone and becomes the recommended historical configuration. Its mean expansions increase from 7,523,791 to 8,700,127 (+15.6%). More records did not improve solution quality. [CSV](benchmarks/grouped_open_summary.csv).

New final objective: independently developed solver with >=99% exact length, <=0.02 mean extra moves, <=2 worst extra moves, <=5 s mean search and 100% coverage on the public reference corpus. Competitive milestone: >=97%, <=0.08 mean extra, <=4 worst extra, <=10 s. See [benchmark protocol v2](benchmarks/PROTOCOL_V2.md) for historical DeepCubeA comparison, fixed corpus roles and measurement rules. The current champion is being measured on the full 496-case reference, new OwnUniform100 and Korf50 time curve.

### Frontier retention results

[Run 47665479559](https://github.com/Neogr1/24-Puzzle/actions/runs/47665479559), all 320 paths replay-validated. Korf50, 10 s / 5M records.

| Mode | Mean error | P95 | Mean expansions | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: |
| Grouped baseline | 1.993% | 4.35% | 8,326,330 | 965.86 |
| Fingerprint | 1.955% | 4.44% | 8,795,228 | 963.70 |
| Reclaim | 2.118% | 5.50% | 7,843,360 | 979.91 |
| Combined | 2.116% | 5.71% | 8,860,647 | 979.75 |

Reclaim reduced restarts from 122 to 61 but did not improve path quality. Fingerprint is promising but the earlier grouped 1.910% record remains the recommendation. [CSV](benchmarks/reclaim_summary.csv).

### Target-directed reverse frontier (experimental)

`--reverse-percent 10` or `--reverse-percent 20` reserves a fraction of the single-thread wall-clock budget and record cap for a reverse weighted search from the goal toward the input, using target-specific Manhattan and LIS line conflict. Forward PDB search uses the remaining budget and record capacity and joins exact full-state matches to stored feasible suffixes. A match does not prove the suffix optimal and never closes the forward node solely because a match was found. The ordinary forward admissible lower bound is preserved. This is an asymmetric two-phase bidirectional pilot, not simultaneous MM/NBS or an exact bidirectional algorithm. [Paired 240-search benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reverse.yml) records meetings, reverse nodes/time and total quality. Counterbalanced mode order, CPU affinity, equal total record/time budgets.

The full quality-v2 baseline workflow was corrected to compute shard offsets before counts (Bash local assignment evaluation); the original incomplete run is not a valid result.

### Frontier retention and fingerprint index (experimental)

`--reclaim-open` retains all improving live OPEN records and their immutable ancestor chains at the record cap, forgetting only unneeded duplicate-table entries. A compaction must recover at least 20% of records or the original restart is used. Rebuild best-g, grouped OPEN and lower buckets; preserve the incumbent and certified lower bound. `--fingerprint-index` stores a 9-bit hash tag in the unused upper bits of a 32-bit slot and still verifies full key equality on tag matches. It is limited to compact indices with <=8,388,607 records. Compare each option and their combination at 5M/10 s on Korf50 and Stress30, with RSS, restart and reclaimed-record counters. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim.yml).


### Hybrid search (Korf50)

[Run 47656385821](https://github.com/Neogr1/24-Puzzle/actions/runs/47656385821), 250 replay-validated solutions, 10 s per board.

| Configuration | Mean error | P95 | Exact length | Mean search time |
| --- | ---: | ---: | ---: | ---: |
| Portfolio single 5M (repeat) | 2.69% | 6.67% | 14/50 | 9.940 s |
| Stitch | 2.65% | 6.67% | 14/50 | 9.936 s |
| Perimeter | 2.61% | 6.67% | 14/50 | 9.936 s |
| Hybrid single | 2.65% | 6.67% | 14/50 | 9.938 s |
| Hybrid dual 3M | **2.60%** | **6.25%** | 13/50 | 9.944 s |

[CSV](benchmarks/hybrid_summary.csv). Best historical mean remains 2.26% (portfolio single 5M); the repeat was 2.69%. The model picker ranks measured Korf50 runs by mean error, then P95 and time, and shows repeat results separately. The recommended model is selected even when its PDB needs preparation; Quick Start selects a ready smaller profile. No automatic large download or generation is performed.

### Packed state and lower-bound buckets (Korf50)

[Run 47657714952](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952): 200 replay-validated paths, single 6666 Zero-Aware Direct + Lazy, packed PDB, adaptive portfolio, 5M records, 10 s per board.

| Configuration | Solved | Mean error | P95 | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 50/50 | 2.87% | 7.48% | 13/50 | 9.921 s | 5,176,774 |
| Fast State | 50/50 | 2.49% | 6.25% | 14/50 | 9.913 s | 5,930,451 |
| Lower Buckets | 50/50 | 2.68% | 7.34% | 13/50 | 9.892 s | 5,615,408 |
| Combined | 50/50 | **2.26%** | **6.25%** | **15/50** | **9.879 s** | **6,427,337** |

Combined expands 24.2% more nodes than the paired baseline. Depth-14 validation passed: 218,893 states, 728,278 directed moves, and 100,000 random move attempts. The 2% mean / 5% P95 target remains open. [Summary CSV](benchmarks/fast_state_summary.csv) · [Raw artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952/artifacts/15991690067).

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --fast-state --bucket-lower --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Table-driven linear conflict (Korf50)

[Run 47658362741](https://github.com/Neogr1/24-Puzzle/actions/runs/47658362741), 200 replay-validated paths, 10 s / 5M records.

| Configuration | Mean error | P95 | Exact length | Mean time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 2.92% | 7.55% | 10/50 | 9.945 s | 4,958,015 |
| Fast Lines | 2.56% | 6.67% | 13/50 | 9.934 s | 5,330,335 |
| Fast State + Bucket | 2.38% | 6.25% | 15/50 | 9.885 s | 6,215,002 |
| All three | **2.03%** | **5.71%** | **16/50** | **9.876 s** | **6,989,385** |

All solved 50/50. The combined configuration improves expansions by 41.0%. Incremental heuristic evaluation for 1M moves: 0.195536 s → 0.149954 s, equal checksum 81831694. Depth-14 validation passed (218,893 states, 728,278 directed moves). [CSV](benchmarks/fast_lines_summary.csv).

### Potential search results

[Run 47660554991](https://github.com/Neogr1/24-Puzzle/actions/runs/47660554991): 320 successful searches, all paths checked, 10 s / 5M records.

| Mode | Korf50 mean | Korf50 P95 | Korf50 exact length | Stress30 mean length | Stress30 mean certified gap upper bound |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline (Fast All) | **2.11%** | **5.94%** | **15/50** | **100.83** | 11.44% |
| Potential | 4.92% | 10.31% | 9/50 | 104.23 | 14.98% |
| Mixed | 2.92% | 7.21% | 12/50 | 101.77 | 11.22% |
| Mixed + restart | 2.70% | 6.19% | 13/50 | 101.63 | **11.09%** |

Baseline remains the recommended strategy. The stress set has unknown optima. [Korf CSV](benchmarks/potential_summary.csv) · [Stress CSV](benchmarks/stress30_summary.csv).

### Six-tile ranking results (Korf50 and Stress30)

[Run 47663485038](https://github.com/Neogr1/24-Puzzle/actions/runs/47663485038): 240 searches completed, all solved and replay-validated, 10 s / 5M records.

| Ranking | Korf50 mean error | P95 | Exact length | Mean search time | Stress30 mean length |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original | 2.111% | **4.35%** | 14/50 | 9.882 s | **100.77** |
| Fixed six | **2.031%** | **4.35%** | **16/50** | 9.880 s | 100.83 |
| Split 3+3 | 2.112% | 5.94% | 15/50 | 9.881 s | **100.77** |

The Korf50 P95 goal is met by the original and fixed ranking in this run. Neither meets the unrounded 2% mean target. Stress30 optima remain unknown. The previous best mean (2.029%) remains the recommendation.

| Microbenchmark | Original | Fixed six | Split 3+3 |
| --- | ---: | ---: | ---: |
| 2M ranks, median of 3 | 10.823 ms | 9.963 ms | 6.001 ms |
| 1M incremental heuristic moves | 135.571 ms | 137.360 ms | 139.594 ms |

All 127,512,000 valid six-position permutations matched the original rank. Full heuristic and incremental checksums matched (81831694); depth-14 validation passed (218,893 states, 728,278 moves). The split rank's isolated speedup does not carry over to incremental evaluation. Keep ranking optional pending repeat and combined measurements.

[Rank summary](benchmarks/rank_summary.csv) · [Stress summary](benchmarks/rank_stress_summary.csv) · [CI microbenchmark](benchmarks/rank_ci_micro.csv) · [Heuristic timings](benchmarks/rank_heuristic.csv).

### Grouped weighted OPEN (experimental)

`--grouped-open` stores one weighted-heap item per nonempty (g,h) bucket, with record IDs kept in insertion order and popped newest-first. Reweighting rebuilds the bucket heap rather than scanning all records. The weighted score and tie-break order remain unchanged; the independent admissible lower-bound accounting is unchanged. Potential ordering is not supported by this option. The original heap remains the default.

[Paired benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-grouped-open.yml) compares ordinary and grouped OPEN at 5M and 8M record limits, on Korf50 and the fixed Stress30 set at 10 s. Tests compare queue order against the ordinary heap, fixed-budget workspace traces, and independent BFS distances. Memory and speed improvements are hypotheses until measured.

### Six-tile permutation ranking (experimental)

`--rank-fixed` specializes the lexicographic partial-permutation rank for six tiles. `--rank-split` uses a 384 KiB table of three-position masks and rank contributions, reducing the number of population counts from four in fixed mode to three. Both return the original archive index. Other pattern sizes retain the generic rank function.

Local standalone C++ microbenchmark, GCC -O3, 2M valid six-position tuples, median of three trials: reference 29.116 ms, fixed 24.196 ms, split 22.274 ms, equal checksum 127509969505357. These are ranking-only times, not full solver times. [CSV](benchmarks/rank_micro.csv). [Paired full benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-rank.yml) checks all 127,512,000 ranks and compares three configurations on Korf50 and the same Stress30 inputs.

### Incumbent-relative potential search (experimental)

After the initial weighted search finds an incumbent of length U, `--potential` ranks OPEN by h/(U−2−g), with out-of-target states ranked last. The target reflects the fixed solution-length parity of a sliding puzzle. The admissible lower-bound queue, reopen rules and path validation are unchanged. `--potential-mix` alternates potential and weighted ordering in response to a lack of improvements; `--stall-restart` permits a restart after three stalled control intervals if sufficient time remains. These are optional policies, evaluated against the latest combined baseline.

[Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-potential.yml): paired Korf50 plus 30 deterministic uniform solvable boards (seed 20261206), 10 s / 5M records per board. The generated stress set has no reference optimal lengths: report solution lengths, certified error upper bounds and excess over the best observed feasible solution, not actual optimality error.

### Table-driven linear conflict (implementation)

`--fast-lines` replaces repeated line LIS computations with a 7,776-byte lookup table and incremental base-six row/column codes. The heuristic value is unchanged. The Korf50 [ablation workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-lines.yml) checks exact heuristic equality and compares four configurations at the same search budget.

### Packed state and lower-bound buckets (experimental)

`--fast-state` updates the packed key by XOR of two tile fields, caches the blank position, and reuses the state heuristic on reopen. `--bucket-lower` replaces the admissible lower-bound heap with exact integer f counts, maintaining counts on expansion and supersession. The weighted priority queue remains unchanged. Both options are available in advanced web settings. [Comparison workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-state.yml).


### Portfolio and record budget (Korf50)

[Run 47654744973](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973), all 300 searches completed and all 300 paths independently replayed in the summary job. Single-threaded, 10 s per board.

| Configuration | Mean error | P95 error | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block dual, 3M | 2.91% | 7.55% | 10/50 | 9.967 s | 4,680,806 |
| Direct + lazy dual, 3M | 2.78% | 6.25% | 10/50 | 9.952 s | 5,408,848 |
| Portfolio dual, 3M | 2.58% | **5.94%** | 12/50 | 9.941 s | 5,297,508 |
| Direct + lazy dual, 5M | 2.46% | 6.25% | 13/50 | 9.949 s | 5,244,396 |
| Portfolio dual, 5M | 2.72% | 7.34% | 13/50 | 9.963 s | 5,083,710 |
| Portfolio single, 5M | **2.26%** | 6.25% | **15/50** | **9.926 s** | 6,082,856 |

All configurations solved 50/50. The single-partition portfolio has the best mean error; the dual 3M portfolio has the best P95. [Summary CSV](benchmarks/portfolio_summary.csv) · [Raw result artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973/artifacts/15990197622).

Best mean-error configuration:

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Perimeter and incumbent stitching (experimental)

`--perimeter 10` builds an exact reverse-BFS table around the goal within the search budget. A forward search record that reaches this perimeter can immediately append its exact suffix. `--stitch` scans incumbent checkpoints against already discovered best-g records at control intervals; it replaces a prefix only when the resulting complete path is shorter and replay-valid. Both are optional and require adaptive search. The web UI exposes their combination with the portfolio strategy.

[Paired Korf50 benchmark](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-hybrid.yml) compares the single 5M portfolio baseline, each optimization separately, their combination, and a dual 3M hybrid. DeepCubeA396 remains untouched for final evaluation.


### Direct index / lazy evaluation (Korf50 and DeepCubeA100)

[Run 47652196596](https://github.com/Neogr1/24-Puzzle/actions/runs/47652196596), 750 searches; all solved. 10 s, 3M records. Each suite is reported separately.

| Configuration | Korf50 mean | Korf50 P95 | Korf50 expansions | DeepCubeA100 mean | DeepCubeA100 P95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block, dual | **2.77%** | 7.34% | 4,133,707 | 1.13% | 4.40% |
| Direct, dual | 2.84% | **7.08%** | 4,453,126 | 1.15% | 4.44% |
| Lazy, dual | 2.97% | **7.08%** | 4,627,113 | 1.11% | 4.40% |
| Direct + Lazy, dual | 2.89% | 7.34% | 4,816,389 | 1.09% | 4.40% |
| Direct + Lazy, single | 3.00% | 7.55% | 5,954,140 | **1.03%** | **4.26%** |

Combined expands 16.5% more nodes on Korf50 than block, without a corresponding mean-error improvement. Direct/lazy remains optional. Full metrics: [CSV](benchmarks/direct_zero_summary.csv). The depth-12 validator passed in both suites.

### Adaptive portfolio (experimental)

`--portfolio --adaptive` rotates legal-move expansion order across workspaces and selects weight biases using observed incumbent improvements and lower-bound gains, with exploration of untried biases. No reference optimum is used. At the same 10 s budget, the next Korf50 benchmark isolates the portfolio effect and increases the retained record limit from 3M to 5M. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio.yml).


### External reference evaluation

| Corpus | Cases | Mean reference length | Purpose |
| --- | ---: | ---: | --- |
| Korf50 | 50 | 100.78 | Development |
| DeepCubeA holdout | 100 | 88.47 | External evaluation |
| DeepCubeA reserve | 396 | 89.65 | Independent final evaluation |
| DeepCubeA full | 496 | 89.41 | Published corpus reproduction |

All 496 published reference paths replay successfully. The reference optimal lengths are attributed to the PDB results in Agostinelli et al. (2019); the full corpus includes the two subsets. The 100-case split is deterministic and fixed before the new benchmark. [Corpus provenance and validation](benchmarks/CORPORA.md) · [External benchmark workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-deepcubea.yml).

Zero-aware lookup now uses a 256-rank block directory to limit binary search within the existing sparse records. The disk format and heuristic values are unchanged.


### DeepCubeA100 results

[Run 47649338954](https://github.com/Neogr1/24-Puzzle/actions/runs/47649338954), 100 paired boards, 10 s, 3M records. All 400 paths were replay-verified when recovering the shard results.

| Mode | Solved | Mean error | P95 error | Exact length | Mean search time |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 100/100 | 1.58% | 5.88% | 57/100 | 9.325 s |
| Multi partition | 100/100 | 1.50% | 6.06% | 58/100 | 9.306 s |
| Zero-aware | 100/100 | **1.04%** | **4.26%** | 65/100 | **9.115 s** |
| Zero-aware + multi | 100/100 | 1.13% | 4.94% | 65/100 | 9.122 s |

Both zero-aware configurations meet the 2% / 5% goal on DeepCubeA100. The harder Korf50 and untouched DeepCubeA396 reserve remain separate evaluation targets. [Summary CSV](benchmarks/deepcubea100_summary.csv) · [Per-case lengths](benchmarks/deepcubea100_results.csv).

### Direct zero-aware lookup and lazy partitions

Local microbenchmark using the actual six-tile group `0_1_2_5_6_7` (artifact 15987406168), 3M uniform rank/blank queries, identical checksums.

| Metric | Block index | Direct index |
| --- | ---: | ---: |
| Lookup time | 0.139130 s | 0.096459 s |
| Index storage (logical array bytes) | 190,973,532 | 120,371,260 |

Of 20,349,395 distinct ranks with overrides, most have one component override (21,630,269 total records). The direct index uses bitmap rank, one 32-bit inline value for singletons, and a separate payload for multiple components or high distances. Distance parity is checked when constructing the index. The local test checked every recorded component and 3M additional queries. These are group-level lookup results, not whole-solver measurements.

`--zero-direct` enables the direct index, using the existing archive. `--lazy-partitions` skips exact zero-aware sums whose parent value plus one cannot exceed the child's current lower bound. Both preserve the original maximum heuristic; the lazy option applies to A* child evaluation, not DFS updates. [Paired Korf50 / DeepCubeA100 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-direct-zero.yml).

```sh
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Korf50: 10-second quality benchmark

[GitHub Actions run 47544676580](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580). All 50 reference boards, 6666 PDB, 1.5M search records, single-threaded. Reference optimal lengths are used only for evaluation.

| Metric | Fixed schedule | Adaptive |
| --- | ---: | ---: |
| Solved | 50/50 | 50/50 |
| Exact-length paths | 3/50 | 7/50 |
| Mean solution length | 110.54 | 104.82 |
| Mean actual error | 9.52% | **3.95%** |
| P95 actual error | 23.30% | 9.26% |
| Mean search time | 4.159 s | 10.013 s |
| Mean expansions | 1,819,467 | 4,816,688 |

Mean error target: ≤5%, achieved on this corpus. [Per-case CSV](benchmarks/korf50_full.csv) · [Full artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580/artifacts/15943560963).

### Full optimization ablation

[Run 47547374794](https://github.com/Neogr1/24-Puzzle/actions/runs/47547374794), all 50 Korf boards. The table was recovered from the ten successful shard artifacts; the original summary job failed. Each case has a 10 s search budget; 1.5M records except the 3M variant.

| Mode | Mean actual error | P95 | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Adaptive | 4.47% | 9.52% | 6/50 | 10.064 s | 4,812,079 |
| Compact | 3.60% | **7.48%** | 7/50 | 10.005 s | 6,508,927 |
| Compact + packed | 3.72% | 7.62% | 7/50 | 10.006 s | 6,066,385 |
| Compact + packed (3M) | **3.46%** | 7.69% | **12/50** | 10.007 s | 5,869,285 |
| Compact + opportunistic refinement | 3.52% | 7.62% | 7/50 | 10.003 s | 7,236,412 |

All modes solved 50/50. [Summary CSV](benchmarks/optimization_full_summary.csv). The next target is mean actual error ≤2%, P95 ≤5%, around 10 s per board. These are measured against reference optima, not estimated from lower bounds. The target has not yet been reached.

### Zero-aware and alternate partitions

The sparse zero-aware supplement stores only blank-connected components whose distance exceeds the blank-independent minimum. No distance quantization is used. In an independent explicit-blank 0-1 BFS test, 303,600 abstract states (3 tiles) and 6,375,600 states (4 tiles) matched exactly; 1,448 and 67,651 states respectively had stronger values. The three-tile test is part of CTest.

An alternate connected six-tile partition (`6666b`) is available. The maximum across both disjoint sums and their diagonal reflections is admissible. `--zero-aware` requires a matching `.bin.zero.gz` file per group. The benchmark compares baseline, sparse zero-aware, multiple partitions, and their combination, all at 3M records. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-zero-aware.yml).

```sh
./build/puzzle24 generate --pdb 6666 --zero-aware
./build/puzzle24 generate --pdb 6666b --zero-aware
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --packed-pdb --compact --adaptive --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

### Zero-aware and alternate partition results (Korf50)

[Run 47648344624](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624), 50 boards, 10 s, 3M records, adaptive / compact / packed. All 200 searches completed; the summary job failed due to overlapping filename prefixes. Results below are recomputed from the ten shard artifacts.

| Mode | Mean actual error | P95 error | Exact length | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 3.23% | 7.69% | 11/50 | 10.008 s | 6,688,095 |
| Zero-aware | 3.27% | 7.62% | 9/50 | 10.006 s | 5,514,507 |
| Two partitions | 3.40% | 7.69% | 12/50 | 10.009 s | 5,460,649 |
| Zero-aware + two partitions | **2.98%** | **7.34%** | 11/50 | 9.957 s | 3,907,679 |

All configurations solved 50/50. The best configuration improves mean quality but does not reach the 2% / 5% target. The sparse supplements add 269.57 MB (6666) and 272.07 MB (6666b) of compressed disk storage, in addition to the base tables. The measured one-million-move incremental lookup time was 0.129 s without and 0.278 s with zero-aware lookup, before the block directory optimization. The new block lookup passed an independent local 4-tile test over 6,375,600 abstract states; its 6-tile performance is being evaluated on the external suite.

[Summary CSV](benchmarks/zero_aware_summary.csv) · [Per-case lengths](benchmarks/zero_aware_full.csv)

### Optimization ablation (local diagnostic pilot)

Korf cases 1, 8, 27; selected difficult inputs, not a representative sample. 10 s, 1.5M records unless otherwise noted.

| Mode | Mean actual error | Mean search time | Mean expansions |
| --- | ---: | ---: | ---: |
| Adaptive | 8.59% | 10.115 s | 4,201,146 |
| Compact index | **6.74%** | 10.002 s | 5,886,116 |
| Reserved path refinement | 10.61% | 8.660 s | 3,564,144 |
| Compact + reserved refinement | 10.64% | 8.509 s | 4,925,660 |
| Compact + packed PDB | **6.74%** | 10.002 s | 5,651,006 |
| Compact + packed 6666/55554 | 7.97% | 10.004 s | 4,186,793 |
| Compact + opportunistic refinement | 7.97% | 10.003 s | 6,656,540 |
| Compact + packed PDB (3M records) | **2.75%** | 10.003 s | 5,215,938 |

[Measurements](benchmarks/optimization_pilot.csv). Packed PDB reduces 6666 table storage in RAM from 510.05 MB to 191.27 MB (excluding search and loader buffers); the original compressed files remain unchanged. Reserved path refinement was slower in quality terms and can leave time unused. The 3M-record configuration achieved lengths 99, 108, and 103 for reference optima 95, 108, and 99. It is the strongest candidate in this diagnostic pilot; confirm on the full corpus before changing defaults.

[Full ablation workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-optimizations.yml)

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

GitHub Actions [run 47542921916](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916), 6666, 10 paired uniform boards, 10 s / 1.5M records.

| Metric | Restart | Reuse |
| --- | ---: | ---: |
| Solved | 10/10 | 10/10 |
| Mean length | 109.00 | 109.20 |
| Mean lower bound | 91.00 | 90.80 |
| Mean gap upper bound | 18.56% | 19.00% |
| Mean search time | 4.075 s | 3.502 s |
| Mean expansions | 1,749,281 | 1,482,613 |

[Experiment artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916/artifacts/15941944100)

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

## Adaptive weight controller

`--adaptive` starts at weight 2.2. Before finding a solution, stalls increase the weight. Once an incumbent U exists, the controller uses the certified gap U/L−1 and elapsed time fraction to set a target weight, then smooths the change. OPEN and best-g are preserved when possible; capacity-limited restarts retain U and L and try nearby weights. The controller continues until the time budget or a proof, rather than stopping after six passes. Reference optimal lengths are never passed to the solver.

## Experimental search optimizations

| Flag | Function |
| --- | --- |
| `--compact` | Open-addressed best-g index with record IDs, replacing the node-based hash map |
| `--packed-pdb` | Direct three-bit MD residual lookup, with raw-byte fallback for out-of-range groups |
| `--refine` | Reserve up to 15% of the search budget for bounded path-window shortening |
| `--opportunistic-refine` | Up to 35 ms of path refinement after each new incumbent; continue global search |

The compact/refinement flags require `--adaptive`. The packed PDB option also works for other search modes. All options are opt-in.

```sh
./build/puzzle24 bench --pdb 6666 --corpus benchmarks/korf50.txt --count 50 --seconds 10 --nodes 3000000 --adaptive --compact --packed-pdb
```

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
