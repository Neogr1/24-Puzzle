# Documentation / 문서 목차

**먼저 읽기** · [33번까지의 연구 흐름과 검증 결과](research/early33.ko.md) · [웹 실행과 업데이트](guide/usage.ko.md) · [실패 36개 추적](../research/survival/README.md) · [빈칸 첫 방문 비용](../research/survival/access.ko.md) · [경로 학습 모델 34](../research/trajectory/README.md)

[12월 16~21일의 실험과 원문 36개](research/dec16-21.ko.md)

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

## Algorithm internals / 알고리즘 상세

[주요 알고리즘 상세 기술 문서 (한국어)](algorithms/README.md): 수식, 실제 제어식, 의사코드, 데이터 구조, 증명 조건, 소스 링크.

## Data and research

- Component-ranked PDB compression: [English](research/component-rank.en.md) | [한국어](research/component-rank.ko.md).
- Cut-budget integer closure: [English](research/cut-budget.en.md) | [한국어](research/cut-budget.ko.md).
- Dual PDB: [English](research/dual-pdb.en.md) | [한국어](research/dual-pdb.ko.md).
- Constructive upper bounds and reusable lookahead: [English](research/constructive-lookahead.en.md) | [한국어](research/constructive-lookahead.ko.md).
- Own exact-distance labels: [English](research/own-exact.en.md) | [한국어](research/own-exact.ko.md).

- Cross-bucket ranking and symmetry portfolio: [Research record](research/cross-bucket-rank.md).
- Arbitrary-target landmark PDB and residual covers: [Research record](research/target-landmark-bidir.md).
- Layer Beam, expanded TT, learned selection: [Research record](research/layer-beam.md).
- Weighted inversion distance cutoff: [Research record](research/inversion-gate.md).
- Online adaptive prefix search: [Research record](research/adaptive-prefix-beam.md).

- [Chain rank and Mix3 research](research/chain-rank.md).
- [SRS and PPSR sequence refinement](research/sequence-refinement.md).
- [Wide, PDB Vector Diversity and Persistent Beam](research/vector-persistent-beam.md).

- [Evaluation protocol](../benchmarks/PROTOCOL_V2.md), [corpus provenance](../benchmarks/CORPORA.md), [machine-readable results](../benchmarks/).
- [Early development log](history/early-roadmap.ko.md), [competitive research log](history/competitive-roadmap.ko.md). Historical status statements are snapshots, not current status.
- [Current roadmap](../ROADMAP.md) contains active priorities only.

## Maintenance

Keep README short: setup, recommended model, current measured baseline, environment and navigation. Update result CSVs, the relevant experiment document and ROADMAP when runs finish; update both README model tables when a reference or recommendation changes. Keep web presets, research candidates, and public-corpus champions distinct. Verify Docker COPY inputs against web/catalog.py and the API's supported flags. Do not label an unmerged research driver as a web model; include run/commit, corpus, flags, time/record budget, hardware, validity checks and decision. Record new experimental work in the corresponding topic document, not README. Update roadmap status and next actions, not a running log. Preserve previous results and PDB artifacts. Keep English and Korean guides aligned. Update the corresponding algorithm internals document when the implementation or its parameters change.

- [Shifted reverse PDB residual cover and integer feasibility](research/reverse-shift-residual.md): actual 6666 audit and threshold gate research.
