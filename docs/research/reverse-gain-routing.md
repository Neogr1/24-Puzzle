# Reverse gain routing, 2026-12-18
Executed local Python analysis on archived Rev8 public496 artifact 16758149769. 352 reverse attempts, 39 positive gains (38 two-move, one four-move), 80 moves, 1746.639756 seconds. Gap = beam_seed - forward_lower. Verify bound availability at routing point before integration.
| Gap minimum | Attempts | Direct gain | Reverse seconds |
|---:|---:|---:|---:|
|16|267|78|1601.840363|
|18|198|72|1263.918802|
|20|134|60|936.371957|
|22|63|42|472.713759|
|24|29|20|217.728190|
|26|14|16|109.138687|
Seven-feature logistic C=.1 with fold-local scaling, stratified five-fold seed42, conditional on reverse attempted: OOF AUC .780290. Raw gap AUC .778406. Top 50/100/150/200/250 OOF scores retain 32/56/68/70/76 moves, 386.907/780.224/1076.037/1380.087/1603.776 seconds. No convincing complexity benefit. Features and threshold exploratory, public data reused. No reference lengths in model.
Gap18 skips 154 attempted cases, 153 final exact and one final miss, forfeits eight observed direct moves, frees 482.721 recorded reverse seconds (0.973 seconds per full corpus case). Gap20 skips218, forfeits20 moves, frees810.268 seconds. All 39 direct reverse improvements retained their post-reverse length in final archived solution; this does not establish counterfactual necessity. Skipping reverse may also lose root lower bound or change forward search trajectory. Retrospective savings not actual runtime or quality improvements.
## Frozen next experiment
Rev8 control, Gate18, Gate20, and Soft18 (reverse cap 2s below gap18, 8s otherwise). Same initial Beam and total nominal 30s, return unused reverse budget to forward; retain existing admissible root reverse bound calculation if independently available, otherwise log loss. Never use reference lengths for routing. Check exact replay, paired W/T/L, mean extra, time/RSS, reverse and forward gains, certificate validity. First run Korf50+Own100 (600 solves), then frozen candidate on fresh disjoint boards and public496; persistent misses diagnostic only. No automatic promotion. No new solver run: direct git DNS fails and connector has no workflow dispatch. Reproduction script tools/research_reverse_gain_routing.py. Production unchanged.