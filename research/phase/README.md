# Fixed-budget relative search experiments

The previous postprocessing study accumulated solutions across multiple passes after a 30-second run. This pilot starts each run with a fresh board and no reference path. The solution length label is read by the reporting harness for verification only. No optima or reference paths enter search.

## Methods

The 30-second control reproduces the Rev8 search stages from commit 122da814. Both arms have the same 250 ms reserve for returning from the final search. The initial Beam attempts widths 512, 2048, 8192, 32768, then 65536 for up to 5 seconds, alternating core rank 6 and diverse rank 7. The final forward Anytime search has the same 32 million record limit, post weight 1.4 and 2-second fixed interval. Each arm spends at most 8 seconds of search on its reverse stage. Peak memory includes resident PDB data. The baseline can skip the reverse stage if its first 12 moves contain no corner checkpoint.

1. Rev8 searches a transformed suffix from the first eligible corner. Only a zero-length fixed prefix permits a global certificate.
2. The candidate uses the whole input as its reverse target, including arbitrary blank locations. First run a reverse beam, then a beam changing orientation after 8 forward moves, both width 32768. Each keeps only strict improvements. The time remaining in the reverse stage is used for a weighted best-first search from the solved board towards the input.
3. The new best-first queue compares depths with weights 1.43 then 1.27. Each record carries two sets of four PDB distances. After a move only the two affected groups need new PDB reads. Immutable parent links, comparison of full state keys and reopening better arrivals preserve replay. The capacity is 12.5 million records. The weighted order and timeouts cannot certify a lower bound. Only the original verified forward search and admissible lower bounds can do that.

For 5 seconds, both policies keep a 100 ms safety reserve. The Guard100-style control reproduces the forward beam schedule and its final up-to-100 ms repair from 498402f4, with the larger reserve. The new arm runs the first three forward passes, two reverse passes (width 8192, switch depths 0 and 8), then the remaining time goes to reverse best-first with an 8-million record cap. A solved lower bound permits early return.

## Inputs and scope

* The 30-second pilot deliberately selects all 42 earlier Rev8 misses plus 18 high-gap earlier successes from run 49288509047. The gap is Beam length minus the larger of the two initial bounds. Exact successes are ordered by decreasing gap then case number. The 60 cases are shuffled with seed 241222. This is a stress test, not a public-496 estimate.
* The 5-second sample uses seed 240005, 56 other public cases, 14 Korf50 cases and 14 uniform cases from the earlier 49784774739 corpus. Case numbers for the latter two groups have offsets 1000 and 2000. No optimal distances are assumed for uniform inputs. Selection is disjoint from the 30-second pilot. These corpora were available in prior work.
* The Linux environment reported AMD EPYC 9V74, nine visible CPUs, GCC 14.2.0. Each search was pinned to a single CPU. Seven forked workers shared read-only table pages. For 30 seconds the control batch ran first, then the candidate batch on the same CPU mapping. For 5 seconds the order alternated per input in the same process. Shared-host load can change throughput. Timing excludes table generation and startup. Parent initialization uses one set of existing PDB tables plus six additional compressed patches. Each child reports Linux ru_maxrss, a cumulative high water mark, including shared tables.
* This branch pins the Rev8 versions of search.hpp and reverse_corner.hpp and the Guard100 versions of sequence_refinement.hpp and targeted_sequence_repair.hpp under research/phase to avoid changing the default solver. The 30-second candidate was compiled before the separate 5-second harness was added. Both timed experiments use the original beam evaluation and the cached best-first engine. The optional beam cache is tested separately.

## Reproduction

Start in the repository root. Prepare **all four** canonical 6666 groups and the six patch files per [relative beam notes](../relative_beam.md). Use the archived input files for exact replication. To recreate them from extracted results, use prepare.py R and sample5.py R L with the same aggregate results directories as those notes. The latter script reads pilot.in in the working directory.

~~~sh
D=benchmarks/relative_phase
cp "$D"/pilot.in "$D"/quick.in .
g++ -Isrc -O3 -march=native -std=c++20 research/phase/duel.cpp -lz -o base
g++ -Isrc -O3 -march=native -std=c++20 -DWITH_ATLAS research/phase/duel.cpp -lz -o duel
./base 0 7 0 60 base <pilot.in
./duel 1 7 0 60 mix <pilot.in
./duel 5 7 0 84 short <quick.in
./duel 6 7 0 84 cached <quick.in
mkdir -p rerun
cp pilot.in quick.in "$D/missed.txt" rerun/
python3 research/phase/collect.py rerun
python3 research/phase/report.py rerun
# To replay the saved measurements without rerunning searches
python3 research/phase/report.py "$D"
~~~

The drivers take mode, worker count, start index (inclusive), end index (exclusive), and a shard filename prefix. Mode 2 selects the reverse best-first alone and mode 3 the two beam passes alone for future ablations. The supplied collection script expects seven workers. Reported signed savings are control length minus candidate length. The two-sided exact sign test omits ties and is descriptive for the selected sample.

## Beam lookup cache

Each live beam node can carry eight 30-bit pattern IDs (stored as 32-bit words), eight one-byte distances and one byte of Manhattan distance. Both representations use the same evaluation order and compare exactly the same keys. The cached kernel reconstructs the two sums from stored distances. Only the changed tile group in each orientation is refreshed. A side flip invalidates the representation and forces full recomputation before expansion. The larger node increases memory bandwidth on candidate copies.

The cache benchmark alternates order per board. The 16 inputs are the first 12 public misses and the first 4 OwnUniform100 boards. All four schedules use width 8192 and a frozen strict upper bound. All 64 pairs agreed on the complete returned path and expansion count. The 48 overlapping cases also matched the archived pre-integration direct-table runs. Replaying the same work took 42.704 seconds without this cache and 24.634 with it (1.734x, 42.3% less time). 60/64 were faster, with a median per-pair ratio of 1.759. For pure reverse the aggregate ratio was 2.002 across 16 pairs. A separate 5-second third arm changes only the beam cache flag, so additional search time is spent in best-first. These execution times do not establish a speedup for the whole solver. The third batch ran later than the interleaved pair.

~~~sh
g++ -Isrc -O3 -march=native -std=c++20 research/phase/cache_ab.cpp -lz -o cache_ab
# miss.in and own.in from the previous relative beam experiment
(head -12 miss.in; head -4 own.in) | taskset -c 7 ./cache_ab 8192 >cache.csv
python3 research/phase/cache_check.py benchmarks/relative_phase
~~~

For per-cohort gains and regressions, run `python3 research/phase/effects.py benchmarks/relative_phase`. See [Korean analysis](RESULTS.ko.md).
