# Usage guide

[Documentation index](../README.md) | [한국어](usage.ko.md)

## Web UI

Run the local browser interface on Windows, macOS or Linux with Docker and Compose:

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

Open [http://localhost:8080](http://localhost:8080). Docker includes three runtime solvers and local trained weights. Early 33 runs with a fixed five-second budget. Click **PDB preparation** to provision missing groups, or select Quick Start for a ready profile; Docker stores them in the named volume. A 6-tile zero-aware group can require substantial generation memory; allocate at least 8 GB to Docker for larger profiles, or use 55554. First PDB generation and PDB loading are separate from search time. Stop with `docker compose down` (keeps the volume).

## Update an existing installation

Keep the current Compose project and its named volume. From the repository root run the following commands.

~~~sh
git switch main
git pull --ff-only
docker compose up -d --build
docker compose ps
~~~

Open the solver and prepare missing tables. Early 33 reuses the four 6666 zero-aware groups and adds six blank-position tables. The ten groups take about 1.95 GB on disk in the local test. The first request loads tables into RAM. The next request can reuse them for ten minutes by default. Switching to Warm2 replaces the in-memory representation. Quick Start works without these tables.

The recommended API settings are `profile=relative`, `strategy=early33`, `seconds=5`, `nodes=0`. Choose another model for 10 or 30 seconds. The display uses 0 as blank by default. The HTTP API uses 24 as blank. On Linux, place puzzle24_relative beside puzzle24. Use Docker Desktop for Early 33 on Windows. The native Windows build falls back to Warm2.

Native alternative: build the C++ binary as below, then `python web/server.py --solver build/puzzle24` (Windows multi-config builds: `python web/server.py --solver build/Release/puzzle24.exe`). Python 3.10+ standard library only. The native UI can generate missing PDBs itself.

The UI accepts 1–24 with 0 as blank, or the CLI convention. It supports random solvable boards, legal tile moves, Korf50 / DeepCubeA100 cases, solver profiles, time/record budgets, path playback and same-session result comparisons. Each request runs the native solver; PDB loading and process startup are included in the separate wall-clock metric. The native server binds to localhost by default; Docker Compose publishes the service on all IPv4 interfaces. The trained weights ship with the image. No cloud account or GPU is required.

### Live progress and playback

The web runner reports native PDB generation layers, completed groups, file loading, runtime index construction, search time budget, expanded nodes, current incumbent and certified lower bound. PDB rank coverage is not a total completion percentage for zero-aware generation. Loading, search and verification times are displayed separately. The five-move path groups can be clicked to seek to a move; Restore returns to the original board without discarding the solution. Progress is opt-in via `--progress` on stderr; the native stdout format is unchanged.

Click **풀이 복사 (Copy solution)** beside the path to copy the complete solution as `16-RULDL LLDDR RRDUU R` (actual move count, hyphen, blank-direction moves grouped in fives). Playback position does not affect the copy. On private-LAN HTTP, the app attempts a legacy clipboard fallback; if blocked, it displays and selects the text for manual copying. New boards and new solves clear the previous copy result.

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

## Recommended zero-aware PDB

Generate the four groups locally (time and memory intensive), or download the four zero-aware artifacts from [run 47648344624](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624) and extract the base and `.zero.gz` files under `db/6666/`. Keep both file types.

```sh
./build/puzzle24 generate --pdb 6666 --zero-aware --compact-generate
./build/puzzle24 verify --pdb 6666 --zero-aware --zero-direct --packed-pdb
```

## Research CLI and Docker scope (2026-12-11)

The web API accepts 1,000–32,000,000 records for packed Component Zero modes, at most 8M for legacy modes, and 0 (automatic width) for Beam modes; Early 33 uses 5 s only, other strategies accept 0.1–120 s (Warm2 >2 s). All three native executables are built and bundled in Docker, with current summary CSVs and benchmark corpora. Use `PDB preparation` for missing 6666 zero-aware files. Component Zero uses `--component-zero --zero-aware --packed-pdb`, not `--zero-direct`. Beam candidates remain experimental; unmerged ID/prefix research is not selectable. Preserve the named volume. CPU only.

Deployment builds use BUILD_TESTING=OFF and do not generate any PDB. CTest and all research tools remain enabled by default in native/CI builds. Existing named volumes are unchanged; first-run Quick Start falls back to Linear Conflict. UI-only changes reuse native compilation layers; use ordinary Docker cache (do not pass --no-cache). Optional faster compilation: `docker compose build --build-arg BUILD_JOBS=4` if CPU/RAM permit; web container startup and HTTP API are separately covered by the `web-modern-smoke.yml` workflow. The current Compose mapping deliberately permits private-LAN access; it is not an authenticated public service.

## Model picker and playback

Open **모델 변경 (Change model)** in the solver panel. Each row represents a unique executable configuration; repeated benchmark runs do not create duplicate choices. Choose a comparison corpus and 5/10/30-second search budget, sort the measured results, and select a model. The chosen budget is also applied to the solver. Missing same-context measurements are explicitly marked; unknown-optimum corpora show mean solution length and solve rate instead of exact-match/error metrics. Historical configurations are available via the checkbox; experimental models are not claimed to be production winners. Quick Start uses a ready small PDB or Linear Conflict. The selected model card shows the source and labeled metrics. Change the search budget directly in the solver panel, or open advanced settings for manual configuration. No separate model benchmark section is needed; session execution history remains.

Board input is collapsible; choose 30/80/160 scramble moves. During playback use the speed selector, step buttons, or Left/Right outside form controls. The complete solution copy format is unchanged.

Rank v2 is selectable as a lower-memory candidate after the full public496 evaluation; Warm2 is the fallback when the Linux relative runner is absent. [Paired results](../../benchmarks/beam_rank_v2_full_5s_summary.csv). No external hosted service is provisioned; use the existing local Docker/LAN setup.

## Resident PDB cache

The first web solve using a PDB starts one native resident process. Only decoded immutable PDB distance tables and indexes are retained; search nodes, OPEN/CLOSED, incumbent and per-request options are fresh. Compatible Component Zero A*/Beam models share one cache. Solving with a different PDB profile replaces it; Linear Conflict solves run separately and do not extend the cache lifetime. The default idle lifetime is 600 seconds from the last PDB solve, refreshed after every PDB solve. The timer cannot expire during that solve. The UI shows remaining idle time and a manual release button. Generation, failures/timeouts, and shutdown clean up the process; disk PDB files remain intact. Linux/glibc malloc_trim releases available unused allocations after requests, but actual RSS varies.

Set `PDB_CACHE_SECONDS=1800` in the Compose project .env for 30 minutes, or 0 to disable (maximum 86400). Apply with `docker compose up -d`. Native server launch supports `--pdb-cache-seconds 600`. Search budget is unchanged; only repeated PDB loading is avoided.
