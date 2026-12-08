# Documentation / 문서 목차

[Project](../README.md) | [한국어 README](../README.ko.md) | [Current roadmap](../ROADMAP.md)

| Topic / 주제 | English | 한국어 |
| --- | --- | --- |
| Build, run, web and LAN | [Usage](guide/usage.en.md) | [실행](guide/usage.ko.md) |
| Solver architecture and validation | [Solver](guide/solver.en.md) | [솔버](guide/solver.ko.md) |
| Benchmark execution environment | [Environment](experiments/environment.en.md) | [실행 환경](experiments/environment.ko.md) |
| Quality baselines and corpora | [Quality](experiments/quality.en.md) | [해 품질](experiments/quality.ko.md) |
| Search and data structures | [Search](experiments/search.en.md) | [탐색](experiments/search.ko.md) |
| Heuristic and PDB | [Heuristics](experiments/heuristics.en.md) | [휴리스틱](experiments/heuristics.ko.md) |
| Large-pattern tracking | [Root tracking](experiments/root.en.md) | [그룹 거리 추적](experiments/root.ko.md) |

## Data and research

- Component-ranked PDB compression: [English](research/component-rank.en.md) | [한국어](research/component-rank.ko.md).
- Cut-budget integer closure: [English](research/cut-budget.en.md) | [한국어](research/cut-budget.ko.md).
- Dual PDB: [English](research/dual-pdb.en.md) | [한국어](research/dual-pdb.ko.md).
- Constructive upper bounds and reusable lookahead: [English](research/constructive-lookahead.en.md) | [한국어](research/constructive-lookahead.ko.md).
- Own exact-distance labels: [English](research/own-exact.en.md) | [한국어](research/own-exact.ko.md).

- [Evaluation protocol](../benchmarks/PROTOCOL_V2.md), [corpus provenance](../benchmarks/CORPORA.md), [machine-readable results](../benchmarks/).
- [Early development log](history/early-roadmap.ko.md), [competitive research log](history/competitive-roadmap.ko.md). Historical status statements are snapshots, not current status.
- [Current roadmap](../ROADMAP.md) contains active priorities only.

## Maintenance

Keep README short: setup, recommended model, current measured baseline, environment and navigation. Update result CSVs and the relevant experiment document when runs finish; include run/commit, corpus, flags, time/record budget, hardware, validity checks and decision. Record new experimental work in the corresponding topic document, not README. Update roadmap status and next actions, not a running log. Preserve previous results and PDB artifacts. Keep English and Korean documents aligned.
