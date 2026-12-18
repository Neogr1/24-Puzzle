# Edge Exhaustion DFS: long-horizon pilot (2026-12-18 KST)

Parent research branch research/long-horizon-hard-pilot, commit db54603d9cbe91b5df539fe4c1329915045d9ff86f86b847dd05ac0a4531277d. Production main unchanged.

## Previous 300-second seeded hard-case pilot
Run 50202219425, aggregate artifact 17185888364. All 36 rows independently replayed/scored. Historical incumbent total extra moves 16 on six deliberately selected persistent misses. End extra/exact/certified: forward 10/1/1; reverse 14/1/1; plain 12/0/0; potential 16/0/0; cycle 12/1/0; bounded DFS 12/2/2. DFS found ref-length paths on cases 343 and 183 at 62.625s and 96.160s; certified at 90.590s and 107.063s. Case 343 reverse found ref length at 15.367s but proof took 250.695s. These are incremental results, not cold times.

## Algorithm and proof invariant
Baseline caches an exact state plus incoming move and an exhausted remaining budget; it writes only after all eligible children have finished. New EdgeExhaustionDFS stores four independent outgoing-edge exhaustion certificates with the exact state. Edge m can be certified if the child admissible heuristic excludes the remaining budget, or if the child completely exhausts all continuations except immediate inverse. A certificate applies to any incoming move for which m is legal/eligible. For a smaller/equal remaining budget it remains valid. On timeout/found, completed siblings may be committed, but incomplete/found edges may never be certified. Recursion can replace table slots; use a local snapshot and merge only when exact keys match. No hash-only pruning. Bounded depth makes the underlying non-backtracking recursion finite. Audit checked 303 BFS-distance/collision/reuse combinations and a deadline-recovery case; prior baseline tested 63.

Two independent variables: cache organization and slots (1,048,576 or 8,388,608), four arms. Both table entry formats are 24 bytes on this platform. New counters record heuristic evaluations; baseline node cache hits and new outgoing-edge hits are not directly comparable. First 300-second matched run uses original six cases plus four randomly selected from the remaining persistent misses using Python Random(241218), IDs 121,229,397,420. Selected diagnostic cohort, not an independent unbiased sample. Each job uses same PDB, initial incumbent, 300 seconds, one CPU affinity. No reference lengths influence solver decisions.

## Local 180-second pilot
AMD EPYC 9V74 virtual CPU, 9 visible CPUs, 9.7 GiB RAM. Eight pinned simultaneous tasks sharing PDB via fork; memory contention and finish order affect wall time. Historical witnesses supplied. All 8 outputs independently replay-validated. No fresh holdout.
| arm | case 183 first exact | 183 proof/timeout | case 343 first exact | 343 proof/timeout | certified |
|---|---:|---:|---:|---:|---:|
| dfs 1M | 178.494 | timeout 180 | 167.221 | timeout 180 | 0/2 |
| dfs 8M | 151.123 | 165.844 | 148.679 | timeout 180 | 1/2 |
| edge 1M | 166.353 | 167.123 | 157.156 | timeout 180 | 1/2 |
| edge 8M | 143.122 | 143.822 | 141.447 | 171.492 | 2/2 |

Same-capacity edge8m reduced mean first exact time by about 5.1%, and old 1M to new 8M by about 17.7%. Peak RSS 555.3 MiB for both 8M arms, 387.3 MiB for both 1M arms. New algorithm and larger cache both appear useful on these two selected problems, not yet generalizable. Local v1 did not count heuristic evaluations; remote v2 adds those counters. The 40-run matrix is Actions run 50216047353.

## Cold validation protocol
Source tests/cold_long_pilot.cpp uses the same Rev8 scheduling (5s beam, <=8s reverse, Warm2 remainder) without reading any archived path. It records trace at beam pass boundaries and completed search intervals, so times are conservative observations, not exact internal per-node timestamps. Preserves every valid global lower bound, unlike the old driver overwriting a partial reverse bound on forward stage return. This is a schedule-matched research implementation, not a bit-for-bit frozen executable. Compare rev8long (300s), rev8dfs (30s Rev8 then 8M original DFS), rev8edge (30s Rev8 then 8M edge DFS), all on the six original diagnostic cases. No test references used inside schedule. If initial path fails, fallback to forward search; if certified, stop early. PDB loading excluded. Use a fresh unseen corpus before any promotion.

## Cold local smoke test (60s)
Case 343 (reference 96). All three modes started from the board without supplied paths; independent replay accepted all outputs. First result reached 102 at roughly 0.04s and 100 at 0.7–1.0s. Rev8long reached 98 at 34.302s; both 30s switch models remained at 100 by 60s. This supports testing switch timing, not rejecting DFS for minutes-scale use. Add rev8edge60 (60s Rev8 then remaining 240s edge8m). Cold run 50216627736, 24 jobs (six original diagnostic cases x four arms). Edge run 50216047353, 40 jobs. Both launched, not yet completed. Local cold times are from three concurrent separately loaded PDB processes, so timing not an isolated benchmark.

## Local raw result rows (independently checked)

### result180
```csv
case,mode,budget,elapsed,reference,seed,length,lower,certified,expanded,peak_nodes,reclaims,restarts,cut,path,events,peak_rss_kib,phases,cache_hits,full_cache_hits,cache_writes,cache_replacements
183,dfs8m,180,165.844246,91,93,91,91,1,238531602,8388608,0,0,0,DRULULURULDLDRDDRUUULDDLDRURURULURRDLLULDDRULDLDDRURRUUULLLDDDRRULDRRDLLURRURDDLURUULDLDRRD,0.000000:93;151.122996:91;,568668,dfs8m:165.843908;,13109018,0,0,0
183,dfs,180,180.001591,91,93,91,79,0,266087562,1048576,0,0,0,DRULULURULDLDRDDRUUULDDLDRURURULURRDLLULDDRULDLDDRURRUUULLLDDDRRULDRRDLLURRURDDLURUULDLDRRD,0.000000:93;178.493672:91;,396636,dfs:180.001264;,12379926,0,0,0
183,edge1m,180,167.123372,91,93,91,91,1,260505251,1048576,0,0,0,DRULULURULDLDRDDRUUULDDLDRURURULURRDLLULDDRULDLDDRURRUUULLLDDDRRULDRRDLLURRURDDLURUULDLDRRD,0.000000:93;166.353123:91;,396636,edge1m:167.122265;,25512348,3086848,260505239,235036199
183,edge8m,180,143.821787,91,93,91,91,1,212896559,8388608,0,0,0,DRULULURULDLDRDDRUUULDDLDRURURULURRDLLULDDRULDLDDRURRUUULLLDDDRRULDRRDLLURRURDDLURUULDLDRRD,0.000000:93;143.122463:91;,568668,edge8m:143.820945;,24226956,2923342,212896550,180489218
343,dfs8m,180,180.005229,96,98,96,78,0,244974102,8388608,0,0,0,RURRUULLLDRDRURDLUUULDRRULLLDRDDLDRRULDRRUULDRUUULLDDLDDRRRUUURULLDRRDDDLUURDLULURRULLDLDDLDRRRR,0.000000:98;148.678604:96;,568668,dfs8m:180.004638;,13988927,0,0,0
343,dfs,180,180.002826,96,98,96,78,0,252129463,1048576,0,0,0,RURRUULLLDRDRURDLUUULDRRULLLDRDDLDRRULDRRUULDRUUULLDDLDDRRRUUURULLDRRDDDLUURDLULURRULLDLDDLDRRRR,0.000000:98;167.221132:96;,396636,dfs:180.001949;,12005817,0,0,0
343,edge1m,180,180.001189,96,98,96,78,0,264257814,1048576,0,0,0,RURRUULLLDRDRURDLUUULDRRULLLDRDDLDRRULDRRUULDRUUULLDDLDDRRRUUURULLDRRDDDLUURDLULURRULLDLDDLDRRRR,0.000000:98;157.155743:96;,396636,edge1m:180.001035;,25411219,3114007,264257786,238284897
343,edge8m,180,171.492186,96,98,96,96,1,242110123,8388608,0,0,0,RURRUULLLDRDRURDLUUULDRRULLLDRDDLDRRULDRRUULDRUUULLDDLDDRRRUUURULLDRRDDDLUURDLULURRULLDLDDLDRRRR,0.000000:98;141.446648:96;,568668,edge8m:171.491498;,28205533,3498313,242110114,204844246
```

### resultcold60
```csv
case,mode,budget,elapsed,reference,found,length,lower,certified,expanded,peak_nodes,path,events,peak_rss_kib,stage_length,stage_elapsed
343,rev8dfs,60,60.028667,96,1,100,90,0,59129680,15638993,RRRUUULLLDDRRUUULDRRULLLDRDDDRUUULDLDDRRRULDRUUURULLLDRDDRUURULLDRRDDDLUUURULLDDLDRRURDLULLLDRURDDRR,0.044388:102;0.972138:100;,943940,100,30.016846
343,rev8edge,60,60.005036,96,1,100,90,0,61620216,15545719,RRRUUULLLDDRRUUULDRRULLLDRDDDRUUULDLDDRRRULDRUUURULLLDRDDRUURULLDRRDDDLUUURULLDDLDRRURDLULLLDRURDDRR,0.046153:102;0.819339:100;,942188,100,30.012454
343,rev8long,60,60.007895,96,1,98,92,0,29978741,31999998,RURRUULLLDRDRDRULUUULDRRULLLDRDDDRUURDLLLDRRRULURUULLDDDRULLDRRRUURULLDRRDDDLUURDLULURRULLDLDDRDRR,0.043109:102;0.705388:100;34.302357:98;,1398048,98,60.007323
```
