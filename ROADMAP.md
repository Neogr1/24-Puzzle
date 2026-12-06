# 개발 로드맵

1차 목표 달성: Korf50 50/50, 평균 10.013초, 실제 평균 오차 3.95%. 2차 목표: Korf50 50/50, 평균 실제 오차 ≤2%, P95 ≤5%, 보드당 약 10초. 실제 오차와 하한 기반 오차 상한을 구분합니다.

| 순서 | 항목 | 상태 |
| --- | --- | --- |
| 1 | 독립 BFS 최적 거리 검증 및 재현 가능한 벤치마크 | 완료 (깊이 14) |
| 2 | Incremental Heuristic Evaluation | 완료 |
| 3 | 6666 PDB 생성 및 55554 비교 | 완료 |
| 4 | Anytime 탐색 정보 재사용 (OPEN 및 best-g) | 구현 및 1차 벤치마크 완료, 선택 옵션 |
| 5 | 1bit Zero-Aware PDB 및 메모리 효율 | 다음 단계 |
| 6 | 공개 최적해 코퍼스 추가 | Korf50 추가 및 전체 비교 Workflow 구성 |
| 7 | 대규모 가치 신경망 학습 및 GPU batch K-Focal | 예정 |

우선순위 기준: 동일 시간 및 메모리 예산의 해 길이, 해결률, 최적성 하한, 확장 노드 수. 변경 전후에는 동일 입력과 동일 예산을 사용합니다.

## 증분 평가 벤치마크

- 55554 + 대각선 대칭, seed 42, 단일 스레드.
- Weighted A*: 균일 무작위 보드 3개, weight 1.5, 첫 해, 30만 노드, 5초.
- IDA*: 80회 비역행 무작위 이동 보드 3개, weight 1, TT 20만, 4초.
- [측정값](benchmarks/incremental_search.csv), [100만 이동](benchmarks/incremental.csv), [BFS 검증](benchmarks/validation.txt).

## 적응형 가중치

- 초기 실험: Korf 첫 3개, 10초 / 150만 레코드, 평균 실제 오차 18.00% → 5.56%.
- 전체 50개 검증 후 가중치 제어, 메모리 예산, 경로 개선 및 Zero-Aware PDB를 비교합니다.

## 추가 실험

- 연속 배열 best-g 인덱스, 런타임 3bit PDB, 제한형 구간 경로 개선 구현.
- 동일 Korf50 전체에서 Compact / Packed / 300만 레코드 / Opportunistic Refinement 비교.
- 다음 후보: 빈칸 인식 PDB, 추가 6666 분할 및 독립 테스트 코퍼스. 1bit ZPDB는 현재 3bit MD 차분과 별개입니다.

- 300만 레코드 Compact + 3bit PDB: 어려운 사례 3개의 평균 실제 오차 2.75% (기존 8.59%). 전체 표본에서 비교 중.

## 2차 목표 진행 상황

| 실험 | 상태 |
| --- | --- |
| 300만 레코드 Compact + 3bit | 전체 Korf50 평균 3.46%, P95 7.69% |
| 희소 Zero-Aware PDB | 구현, 소규모 독립 검증 완료 |
| 추가 분할 6666b | 구현 |
| 6타일 Zero-Aware 생성 및 전체 비교 | Workflow 구성 |
| 1bit ZPDB / 신경망 | 후속 후보 |
