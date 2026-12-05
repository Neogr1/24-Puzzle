# 개발 로드맵

| 순서 | 항목 | 상태 |
| --- | --- | --- |
| 1 | 독립 BFS 최적 거리 검증 및 재현 가능한 벤치마크 | 완료 (깊이 14) |
| 2 | Incremental Heuristic Evaluation | 완료 |
| 3 | 6666 PDB 생성 및 55554 비교 | 완료 |
| 4 | Anytime 탐색 정보 재사용 (OPEN 및 best-g) | 구현 및 1차 벤치마크 완료, 선택 옵션 |
| 5 | 1bit Zero-Aware PDB 및 메모리 효율 | 다음 단계 |
| 6 | 공개 최적해 코퍼스 추가 | 예정 |
| 7 | 대규모 가치 신경망 학습 및 GPU batch K-Focal | 예정 |

우선순위 기준: 동일 시간 및 메모리 예산의 해 길이, 해결률, 최적성 하한, 확장 노드 수. 변경 전후에는 동일 입력과 동일 예산을 사용합니다.

## 증분 평가 벤치마크

- 55554 + 대각선 대칭, seed 42, 단일 스레드.
- Weighted A*: 균일 무작위 보드 3개, weight 1.5, 첫 해, 30만 노드, 5초.
- IDA*: 80회 비역행 무작위 이동 보드 3개, weight 1, TT 20만, 4초.
- [측정값](benchmarks/incremental_search.csv), [100만 이동](benchmarks/incremental.csv), [BFS 검증](benchmarks/validation.txt).
