# Long-horizon hard-case pilot (2026-12-18 KST)

Frozen parent: 122da814212bb8889ab798c8b5c485db36484bae3600299766ded5dac60aa925 (Rev8 full Phase A).
No production changes. The 35 diagnostic cases in benchmarks/hard_seeded.txt were selected because all four archived 30s solver results were above the published reference length. Each seed is the Rev8 path, independently checked by the runner and scorer. Reference lengths are used only for post-search validation/scoring, never for target selection, stopping, or arm ranking. These are not blind holdout data.

Source archives: full Rev8 artifact 16758149769, earlier Seed5 artifact 16734814982, both for DeepCubeA496. The fixed 6666 PDB archives are from run 47648344624 (zero-pdb-6666-*). Local bytes matched their four published artifact digests.

## Experiment
Six diagnostic cases: 41, 351 (both +4), 424, 172, 343, 183 (all +2, differing reference lengths and reverse-corner availability). Same initial path and same 32M forward record budget where applicable. 300 seconds **additional** time, excluding PDB loading and original 30s solve. Each Actions job executes one case/arm with one CPU affinity; no simultaneous competitors in the job. Record path, lower bound, proof status, expanded nodes, peak records, peak RSS and strictly improving incumbent timestamps at checkpoints 30/60/120/300 seconds.

- forward: existing Warm2 packed single-pass reclaim with 2s weight 1.4.
- reverse: earliest corner on the incumbent (even beyond the production 12-move cap); optimize the suffix with Warm2. A conditional suffix certificate is never promoted to a global certificate unless cut=0.
- plain: matched control for potential; disable ranked reclaim and the fixed weight window.
- potential: grouped priority h/(U-2-g), where U is current incumbent, with reclaim and fixed-weight window disabled as required by frozen solver.
- cycle: new 60-second alternating forward / reverse / potential phases, keeping the incumbent and best valid global bound. If no corner <=12 on the current path then potential instead. Fresh workspaces per phase, no frontier-sharing claim.
- dfs: bounded depth-first search with fully exhausted-subproblem transposition cache, target U-2, updated after improvements. Exhaustion can prove U optimal using move parity.

No arm is assumed to be superior. A 5-minute seeded improvement does not establish cold 5-minute performance. Follow with matched end-to-end runs and a fresh independent corpus before promotion. Compare potential to plain to isolate priority ordering; forward and reverse also differ by state normalization and possible suffix restriction. Report both reference matches and actual certificates. The 35-case list is for diagnosis, not model selection for general deployment.

Local commands: compile with g++ -std=c++20 -O3 -Isrc tests/long_hard_pilot.cpp -lz -o long_hard_pilot; mkdir -p results; ./long_hard_pilot db benchmarks/hard_seeded.txt 300 41:forward. Runner supports multiple forked jobs for local pilots (use isolated single-arm jobs for confirmatory timing). 
