# 120-second local hard-case pilot results (2026-12-18 KST)

Actual runs using the frozen 6666 packed zero-aware component PDB, all four ZIP SHA256 digests matched published artifacts. AMD EPYC 9V74 virtual execution environment, 9 visible CPUs, 9.7 GiB RAM; local processes pinned to distinct available CPUs within each batch, PDB shared within each forked batch. Different batches had different co-runners, thus not a precise timing speed ranking. Budget is additional 120s excluding PDB loading and historical 30s solve. Both cases from the 35 persistent failures, chosen as one +4 and one difficult +2 root-corner case. All 12 final paths replayed independently and matched published reference lengths/boards. No new exact match/certificate.

| arm | case41 (ref99, seed103) | case424 (ref108, seed110) | mean expanded | restarts total |
|---|---:|---:|---:|---:|
| forward | 101 | 110 | 61,727,446 | 7 |
| reverse | 103 | 110 | 59,805,550 | 6 |
| plain | 101 | 110 | 60,717,444 | 6 |
| potential | 103 | 110 | 55,767,012 | 6 |
| dfs | 103 | 110 | 196,154,256 | 0 |
| wide (48M) | 101 | 110 | 61,799,010 | 4 |

Case41 improvements at 16.941s (forward), 26.470s (plain), 17.939s (wide), same path in all three. All gains occurred before 30s of added time and no arm improved after 30s through 120s. Wide reduces restarts but does not shorten either output. Peak process RSS 1,880.1 MiB wide; 1,358.3 MiB plain; 387.6 MiB DFS. RSS not captured for initial forward/reverse/potential batches. DFS expands ~3x more than forward but finds no gains. Reclaim successes: zero except case424 reverse (1). Three to four capacity-driven restarts on standard arms except DFS, two at 48M. 32M/48M cap observed for all packed arms. This is evidence of cap pressure, not proof that reclaim threshold is the cause or that more memory cannot help.

Initial potential invocation was correctly rejected by solver option guards (incompatible with fixed weight and ranked reclaim); corrected configuration disabled both and reran both full 120-second arms. Plain controls for disabled options. Final result paths validated with independent replay; internal incumbent trace observed at completed solver intervals, so exact improvement time may have small overhead. Existing reverse and forward local rows used the v1 runner and do not include RSS; v3 additional arms capture RSS and overall elapsed. No production integration.

Next: 300-second six-arm six-case pilot launched in Actions run 50202219425 (frozen commit 8b35e2527ffa70f4f8ce9ff1908e7b61b92faf018dc75e5ccc722f5859562d67). Wide was added only after that run was launched, and is not part of its matrix. Compare thresholds for frontier reclaim (e.g. 5/10/20% with costs and retained records logged), fixed-prefix search and a true cold 300-second comparison after pilot. Use a separate untouched corpus for general claims.

## Raw validated rows
```csv
case,mode,budget,elapsed,reference,seed,length,lower,certified,expanded,peak_nodes,reclaims,restarts,cut,path,events,peak_rss_kib,phases
41,dfs,120,120.001795,99,103,103,75,0,180283385,1048576,0,0,0,ULDRUULDRUUULDDRUULDDRURRDRDLDLULURRDDRUULURDLDLUUURDRULDLULDDRURDDDLLLURRURDLDRURUULDLDDLLURURULDDDRRR,0.000000:103;,396852,dfs:0:120.000016;
41,forward,120,120.058971,99,103,101,89,0,60070769,31999998,0,3,0,UULDDRURRUUURDDDLUUULDDRDDLUURDDRUUULDDDLUULUURRDDRULLLLURDLDDRUULDRDRURDLLLURRUULLDDRRDLDLUURRURDDRD,0.000000:103;16.941035:101;,,
41,plain,120,120.059493,99,103,101,89,0,58954616,31999997,0,3,0,UULDDRURRUUURDDDLUUULDDRDDLUURDDRUUULDDDLUULUURRDDRULLLLURDLDDRUULDRDRURDLLLURRUULLDDRRDLDLUURRURDDRD,0.000000:103;26.469852:101;,1389008,plain:0:120.059060;
41,potential,120,120.055552,99,103,103,87,0,53318526,31999998,0,3,0,ULDRUULDRUUULDDRUULDDRURRDRDLDLULURRDDRUULURDLDLUUURDRULDLULDDRURDDDLLLURRURDLDRURUULDLDDLLURURULDDDRRR,0.000000:103;,,
41,reverse,120,120.053756,99,103,103,75,0,57755608,31999998,0,3,3,ULDRUULDRUUULDDRUULDDRURRDRDLDLULURRDDRUULURDLDLUUURDRULDLULDDRURDDDLLLURRURDLDRURUULDLDDLLURURULDDDRRR,0.000000:103;,,
41,wide,120,120.031875,99,103,101,89,0,59995989,47999998,0,2,0,UULDDRURRUUURDDDLUUULDDRDDLUURDDRUUULDDDLUULUURRDDRULLLLURDLDDRUULDRDRURDLLLURRUULLDDRRDLDLUURRURDDRD,0.000000:103;17.938654:101;,1925176,wide:0:120.031238;
424,dfs,120,120.004664,108,110,110,88,0,212025128,1048576,0,0,0,ULLLUUURDDLLDDRRUULUURDDRDLLUULURRDRRDDLDRULLLURRUULDLLDDDRUURULLDDDRRRUULULLDDRRDLURRUULLLDDRRRUULURDRULDDDDR,0.000000:110;,396852,dfs:0:120.000084;
424,forward,120,120.017616,108,110,110,100,0,63384124,31999998,0,4,0,ULLLUUURDDLLDDRRUULUURDDRDLLUULURRDRRDDLDRULLLURRUULDLLDDDRUURULLDDDRRRUULULLDDRRDLURRUULLLDDRRRUULURDRULDDDDR,0.000000:110;,,
424,plain,120,120.064661,108,110,110,100,0,62480272,31999998,0,3,0,ULLLUUURDDLLDDRRUULUURDDRDLLUULURRDRRDDLDRULLLURRUULDLLDDDRUURULLDDDRRRUULULLDDRRDLURRUULLLDDRRRUULURDRULDDDDR,0.000000:110;,1390892,plain:0:120.064324;
424,potential,120,120.043709,108,110,110,98,0,58215499,31999999,0,3,0,ULLLUUURDDLLDDRRUULUURDDRDLLUULURRDRRDDLDRULLLURRUULDLLDDDRUURULLDDDRRRUULULLDDRRDLURRUULLLDDRRRUULURDRULDDDDR,0.000000:110;,,
424,reverse,120,120.043492,108,110,110,102,0,61855493,31999998,1,3,0,ULLLUUURDDLLDDRRUULUURDDRDLLUULURRDRRDDLDRULLLURRUULDLLDDDRUURULLDDDRRRUULULLDDRRDLURRUULLLDDRRRUULURDRULDDDDR,0.000000:110;,,
424,wide,120,120.038556,108,110,110,100,0,63602030,47999999,0,2,0,ULLLUUURDDLLDDRRUULUURDDRDLLUULURRDRRDDLDRULLLURRUULDLLDDDRUURULLDDDRRRUULULLDDRRDLURRUULLLDDRRRUULURDRULDDDDR,0.000000:110;,1909060,wide:0:120.038193;
```
