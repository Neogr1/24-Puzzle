# 개발 로드맵

최종 목표: 자체 모델로 DeepCubeA의 해 품질 및 탐색 효율을 능가. 공개 참조 코퍼스 최적 길이 ≥99%, 평균 초과 ≤0.02회, 최대 ≤2회, 평균 탐색 ≤5초, 100% 해결. [평가 규격](benchmarks/PROTOCOL_V2.md).

## 현재 기준

- 추천: Grouped OPEN 6666 Zero-Aware, 500만 레코드, Korf50 최신 paired 기준선 평균 1.8353%, P95 4.3478% (동일 모델의 재측정).
- 경쟁 기준선: DeepCubeA496 345/496 최적 길이, 평균 초과 0.754회, 평균 탐색 8.762초. 동일 하드웨어 직접 비교 미완료.
- 12+12/8+8+8 및 7665 base는 전체 품질 또는 자원 대비 이득 부족으로 미채택. 기존 7타일 파일 보존.

## 진행 중 및 다음 우선순위

1. 7656의 정확성, PDB 로딩 및 RSS, 5/10초 paired 품질 우선 확인. 2GiB 초과 시 base MD residual 압축 또는 로딩/캐시 개선을 먼저 수행.
2. 5초 8M 후보는 6M/7M 및 시간 기반 portfolio 전환을 비교하여 10초 tail 악화를 설명. 새 seed 및 반복 검증 전 default 유지.
3. 큰 패턴의 추가 하한이 약하면 자체 정확 거리 데이터의 학습 순서 후보로 연구 자원 전환. 최종 고정 코퍼스 496개는 후보 동결 후 검증하고 별도 신규 hard corpus로 일반화 확인.


| 과제 | 상태 | 다음 결정 |
| --- | --- | --- |
| 투영 상태 공유 하한 | [320회 비교 완료](https://github.com/Neogr1/24-Puzzle/actions/runs/47675941012), 미채택 | 평균 2.171% vs 기준선 1.835%; 기존 하한 강화 0.024%에 그쳐 잠정 보류 |
| 자체 정확 거리 데이터 | [144개 구축 실험](https://github.com/Neogr1/24-Puzzle/actions/workflows/own-exact-labels.yml), 완료, 107/144 증명 및 4923 레이블, 독립 replay 통과 | hard cohort 확충 및 PDB 잔차 추출; [연구 문서](docs/research/own-exact.ko.md) |
| Dual PDB | eager 및 deferred 미채택 (lazy4 2.10% vs 1.87%, lazy_all 2.76%) | [연구 문서](docs/research/dual-pdb.ko.md), 비용 대비 이득 부족으로 보류; 기본 모델 유지 |
| 7타일 Zero-Aware / 연결요소 압축 | gated 160회 완료: Korf50 RSS 964.7→689.5MiB, 해 품질 거의 동일, Stress30 소폭 악화; 저메모리 후보 유지 | [연구 문서](docs/research/component-rank.ko.md), 5s gated8M 평균 초과 3.44→2.64, 10s 2.12→2.68으로 조건부 후보; 7타일 단일 그룹 40.67억 상태 생성 완료, 7656 실제 solver paired 5/10s 신규 실행. peak RSS/강건성 기준 확인 후 채택 |
| 학습 기반 잔차 | 연구 | 자체 정확 데이터에서 PDB 잔차 예측, 탐색 순서 전용; 누출 방지 평가 |
| Cut-budget integer closure / Dual cut | 8-puzzle 개선, 5×5 3타일 264 PDB 실험 추가 하한 강화 0 | [연구 문서](docs/research/cut-budget.ko.md), 3타일 구성 보류; 큰 패턴/교차 그룹의 추가 정보 이득 확인 전 대형 생성 금지 |
| 양방향 탐색 | 후보 | 실제 하한 강도 및 탐색 예산 대비 효과 확인 |

새 후보는 동일 입력/예산의 paired 측정과 검증 후 채택합니다. 실험 상태 및 결과는 [분야별 문서](docs/README.md)에 기록합니다. 과거 로드맵은 [초기 이력](docs/history/early-roadmap.ko.md), [경쟁 목표 전환 이후](docs/history/competitive-roadmap.ko.md)에 보존했습니다.
