# Cut-budget integer closure research (2026-12-07)

[한국어](cut-budget.ko.md) | [Index](../README.md)

## Hypothesis and admissibility

Each actual 5×5 move crosses exactly one of eight grid cuts. For each cut i let m_i count tiles whose start and goal lie on opposite sides. The actual crossing count is c_i=m_i+2x_i for nonnegative integer x_i. Construct explicit-blank abstract PDBs charging one for tracked moves crossing a selected cut subset S and zero otherwise. Summing over disjoint tile groups, then maximizing across partitions gives L_S≤c(S), hence x(S)≥(L_S−m(S))/2. Row/column LIS conflict counts give additional vertical/horizontal constraints. Every actual solution is feasible, so MD+2 min sum(x) is admissible. Disjoint cut-mask cover is a cheaper relaxation. Gated dual preserves spatial cut costs along the reversed path; use the existing fixed-goal PDB only when its blank can be connected without tracked moves, otherwise use mandatory crossing counts. Combine regular/dual constraints by max. Dual consistency is not guaranteed.

Related work: [Additive Pattern Database Heuristics](https://arxiv.org/abs/1107.0050), [Early Work on Optimization-based Heuristics for the Sliding Tile Puzzle](https://tzin.bgu.ac.il/~felner/2015/VCT.pdf), [Dual Lookups in Pattern Databases](https://ijcai.org/proceedings/2005/12). General cost partitioning, integer covers and dual lookups are not novel. Independently investigate the specific spatial cut budget closure; no claim of worldwide priority.

## Independent experiment

[Source](../../tests/cut_budget_pilot.cpp), [CSV](../../benchmarks/cut_budget_pilot.csv). 3×3, four 4-tile groups in two 4+4 partitions, 15 nonempty cut masks, 60 separate 0-1 BFS tables. Entire concrete BFS: 181440 states and 483840 directed edges. Baseline max regular full-cost additive sum and line conflict. Axis improves 715 states, disjoint 1230, integer 4145, scalar dual 5812, dual integer 11996. Dual integer improves 6188 states over scalar dual, gain sum 12378. Zero admissibility violations in all variants; zero consistency violations in nondual modes; scalar dual 3966 and dual integer 3888 directed violations. Mean lower bound 19.7842→19.9196; maximum gain six. Not demonstrated 24-puzzle search speed or solution quality.

Local execution /mnt/data/cut-rd/cut_budget.cpp, results.csv, test.log. GCC 14.2.0, AMD EPYC 9V74, Linux 6.18.64 x86_64, C++20 -O3 -Wall -Wextra -Werror, single unpinned process. Wall 0.40s, RSS 26024KiB, exit 0; table generation 0.0564s and all-state evaluation 0.2510s. Reproduce g++ -std=c++20 -O3 -Wall -Wextra -Werror tests/cut_budget_pilot.cpp -o /tmp/cut_budget && /usr/bin/time -v /tmp/cut_budget. Added to CTest, integration CI pending.

Next: actual 5×5 3-tile pilot, select singleton/axis/selected pair/full masks among eight cuts; measure strength/cost. Do not generate all 255 masks at 6666 scale. Use safe disjoint/cover bounds or a bounded exact closure for eight variables. Compare under equal PDB budget and paired search before adoption.

## 5×5 three-tile expansion: negative result (2026-12-07)

[Source](../../tests/cut_budget_5x5_pilot.cpp), [CSV](../../benchmarks/cut_budget_5x5_pilot.csv). Split 6666 into eight triples; 8 singleton + 6 adjacent same-axis pair + 16 cross-axis pair + 2 axes + full = 33 masks. Shared graph, 264 explicit-blank 0-1 BFS tables (303600 valid states each), dense bytes 103125000. Baseline is same triple full-cost additive max LC, not 6666. Greedy marginal disjoint-cover selection on 300 parity-corrected uniform training boards selects no extra masks. Held-out 1000 uniform (unknown optimum), depth12 exact BFS 42272, Korf50 50. Axis/disjoint/integer/selected gain zero states, zero known-reference violations, zero bounded integer cutoffs. Mean lower 10.8057/79.335/78.74. No dual or four-to-six-tile audit in this experiment. Defer triple configuration; investigate larger or crossing groups only if information gain warrants cost.

Local /mnt/data/cut5-rd/pilot.cpp, results.csv, test.log, exit 0, GCC 14.2.0 C++20 -O3 -Wall -Wextra -Werror, AMD EPYC 9V74 Linux 6.18.64, single unpinned process, wall 1.44s, peak RSS 126196KiB, generation 1.31034s. Reproduce: g++ -std=c++20 -O3 -Wall -Wextra -Werror tests/cut_budget_5x5_pilot.cpp -o /tmp/cut5; awk '!/^#/ && NF { $1=""; print }' benchmarks/korf50.txt > /tmp/korf5.txt; /usr/bin/time -v /tmp/cut5 /tmp/korf5.txt. Optional file is distance + 25 tiles. Not added to CTest (standalone research). Local clone DNS unavailable; committed through connector.
