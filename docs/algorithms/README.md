# 알고리즘 기술 문서

[전체 문서 목차](../README.md) | [한국어 README](../../README.ko.md) | [ROADMAP](../../ROADMAP.md)

이 폴더는 실제 코드의 동작 원리를 설명한다. 실험 이력과 최신 채택 판단은 각각 experiments/, research/, ROADMAP.md에 유지한다. 33번의 탐색 순서와 평가 기준은 [연구 기록](../research/early33.ko.md)에서 확인할 수 있다. 이전 알고리즘은 12월 11일 구현을 기준으로 설명한다.

| 문서 | 설명 |
| --- | --- |
| [휴리스틱과 PDB](heuristics.ko.md) | MD/LIS LC, additive 6666, Zero-Aware/ComponentRank, 압축, 대칭, 증분 및 lazy 조회 |
| [Anytime 검색과 Warm2](anytime-search.ko.md) | A*, IDA*, Weighted A*, 실제 adaptive/portfolio 제어식, Grouped OPEN, packed/dense/reclaim, 최적성 인증 |
| [Layer Beam과 학습 순위](beam-search.ko.md) | 깊이별 탐색, 폭 스케줄, Rank-Tie/Global, 모델 계수와 특징, 24바이트 기록, 실행과 한계 |
| [Adaptive Prefix 및 Weighted ID](adaptive-prefix.ko.md) | ID 갱신, 가중 gate, subtree 독립 정책, 온라인 X/CUT/MAXLEN 제어, 지속 frontier, 스케줄러 |

## 모델과 구현 조합

| 모델 | 공통 하한 | 검색 구성 | 웹 노출 |
| --- | --- | --- | --- |
| Light/IDA*/A* | LC 또는 선택 PDB | 기본 완전 탐색(제한 내) | 지원 |
| Grouped OPEN | Direct Zero-Aware + Lazy 등 | 기존 Adaptive Portfolio | 지원 |
| Packed32 / Dense32 | Component Zero + Lazy | packed record / dense index | 지원 |
| Reclaim20 / Single20 | 동일 | ranked reclaim / single-pass | 지원 |
| Warm2 32M | 동일 | Single20 + 초기 개선 weight1.4 | 지원 |
| [Early 33](../research/early33.ko.md) | 6666 + 빈칸 보정표 | 상대 순열, 학습 순위, 초기 해에 따른 방향 전환 | Docker 기본 선택(5초) |
| Pure Beam | 동일 | depth-layer + hash tie | 실험 프리셋 |
| Rank-Tie / Rank-Global | 동일 | depth-layer + frozen cheap5 | 연구 프리셋 |
| ID-Fixed / ID-Adaptive | 동일 | Rank-Tie + speculative gate | 연구 브랜치 |
| Prefix-Fixed / Prefix-Adaptive | 동일 | persistent prefix arms + feedback | 연구 브랜치 |

모델의 최적해율/오차는 반드시 같은 데이터셋과 시간 예산의 실측으로 비교한다. 탐색 순위를 결정하는 점수와 인증에 사용하는 허용적 하한을 구분한다. PDB 로딩/생성 시간과 탐색 시간도 구분한다.

## 유지보수

새로운 주요 알고리즘이나 옵션이 추가되면 관련 문서의 수식, 실제 코드 링크, 의사코드, 파라미터 범위, 인증 조건 및 미구현/미채택 한계를 함께 갱신한다. 최신 기록을 재차 README에 붙이지 않는다. 상세 기술 문서는 한국어를 기준으로 추가하였으며 기존 한·영문 실행 가이드는 유지한다.
