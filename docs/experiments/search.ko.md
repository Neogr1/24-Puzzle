# 탐색 및 자료구조 실험

[문서 목차](../README.md) | [English](search.en.md)

## Incumbent-bounded DFS 결과

[실험 #47670024057](https://github.com/Neogr1/24-Puzzle/actions/runs/47670024057), 320회 전체 경로 검증(Korf50 및 Stress30, 10초 / 500만 레코드).

| 방식 | 평균 오차 | P95 오차 | 최적 길이 | 평균 확장 노드 | Stress30 평균 해 길이 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기준선 | **1.915%** | **4.44%** | **17/50** | 8,696,538 | **100.57** |
| Polish25 | 2.059% | 5.50% | 16/50 | 13,700,523 | 101.17 |
| Polish50 | 3.135% | 7.62% | 11/50 | 18,763,487 | 101.97 |
| Ascending50 | 3.042% | 7.62% | 12/50 | 18,912,756 | 102.17 |

모든 보드를 해결했지만 확장 노드가 크게 증가한 것과 달리 해 품질은 악화되었습니다. Korf50에서 DFS 단계의 incumbent 개선 횟수는 세 방식에서 각각 0/1/1회였습니다. Ascending50은 최적성 증명 3개로 기준선 1개보다 많지만 전체 해 품질 저하를 상쇄하지 못합니다. Grouped OPEN 추천 유지. [CSV](../../benchmarks/polish_summary.csv).

## Incumbent-bounded DFS 개선 탐색 (실험)

`--polish-percent 25|50`은 해를 확보한 이후 동일 총 시간 예산의 일부를 제한 깊이 DFS에 배분합니다. Weighted Workspace를 해제하고, U−2 비용 이하에서 증분 PDB, 낮은 h 우선 자식 탐색, 제한 크기 전체 상태 TT를 사용합니다. TT는 직전 이동 및 남은 비용을 포함하고 완전히 탐색한 실패 하위 문제만 저장합니다. 탐색이 완료되지 않은 상태는 가지치기에 사용하지 않습니다. 비용 한도를 모두 탐색하면 홀짝성에 따라 최적해 하한을 올릴 수 있습니다. `--polish-ascending`은 기존 증명된 하한부터 시작합니다. 최초 해가 늦게 발견되면 DFS 예산이 줄거나 없어질 수 있으며 시간 초과 시 기존 해를 유지합니다. [Korf50/Stress30 비교](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-polish.yml).


## Frontier 보존 실험 결과

[실험 #47665479559](https://github.com/Neogr1/24-Puzzle/actions/runs/47665479559), 320회 전체 해결 및 경로 검증. Korf50 10초 / 500만 레코드.

| 구성 | 평균 오차 | P95 | 평균 확장 노드 | Peak RSS MiB |
| --- | ---: | ---: | ---: | ---: |
| Grouped 기준선 | 1.993% | 4.35% | 8,326,330 | 965.86 |
| Fingerprint | 1.955% | 4.44% | 8,795,228 | 963.70 |
| Reclaim | 2.118% | 5.50% | 7,843,360 | 979.91 |
| 결합 | 2.116% | 5.71% | 8,860,647 | 979.75 |

Reclaim은 재시작 122 → 61회로 감소했지만 해 품질은 악화되었습니다. Fingerprint는 후속 후보이며 이전 Grouped 평균 1.910% 기록을 추천으로 유지합니다. [CSV](../../benchmarks/reclaim_summary.csv).

## 목표 지향 역방향 Frontier (실험)

`--reverse-percent 10`, `--reverse-percent 20`은 단일 CPU 탐색 시간과 레코드 예산의 일부를 목표 상태에서 입력 방향으로 진행하는 역방향 Weighted Search에 할당합니다. 임의 목표용 Manhattan/LIS를 사용하고 남은 시간 및 레코드로 정방향 PDB 탐색을 진행합니다. 동일한 전체 상태를 발견하면 저장된 유효 접미 경로를 결합합니다. 역방향 경로는 최적임을 가정하지 않으므로 만남만으로 정방향 상태를 제거하지 않으며 기존 정방향 허용적 하한을 유지합니다. 동시 MM/NBS나 최적 양방향 탐색과 구분되는 비대칭 2단계 실험입니다. [240회 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reverse.yml)는 만남 횟수, 역방향 노드·시간 및 해 품질을 기록하고 모드 순서를 교차 배치하며 CPU affinity 및 동일 총 예산을 사용합니다.

Quality-v2 기준선 Workflow의 Bash 샤드 시작 위치/개수 동시 선언 오류를 수정했습니다. 최초 불완전 실행은 유효한 평가로 사용하지 않습니다.

## Frontier 보존 및 Fingerprint Index (실험)

`--reclaim-open`은 레코드 한도에서 개선 가능성이 남은 모든 OPEN과 부모 경로를 보존하면서 불필요한 중복 검사 레코드를 회수합니다. 20% 이상 회수하지 못하면 기존 재시작으로 돌아갑니다. best-g, Grouped OPEN 및 하한 Bucket을 재구성하고 최선 해와 하한을 유지합니다. `--fingerprint-index`는 32bit 슬롯의 상위 9bit에 해시 태그를 저장해 불필요한 상태 비교를 줄이며, 태그 일치 시 전체 상태를 확인합니다. Compact Index 및 8,388,607개 이하 레코드에서 사용할 수 있습니다. Korf50/Stress30 500만·10초에서 각각 및 결합 효과, RSS, 재시작 및 회수량을 비교합니다. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim.yml)


## Hybrid 탐색 결과 (Korf50)

[실험 #47656385821](https://github.com/Neogr1/24-Puzzle/actions/runs/47656385821), 250개 해 경로 검증, 보드당 10초.

| 구성 | 평균 오차 | P95 | 최적 길이 일치 | 평균 탐색 시간 |
| --- | ---: | ---: | ---: | ---: |
| Portfolio 단일 500만 (재측정) | 2.69% | 6.67% | 14/50 | 9.940초 |
| Stitch | 2.65% | 6.67% | 14/50 | 9.936초 |
| Perimeter | 2.61% | 6.67% | 14/50 | 9.936초 |
| Hybrid 단일 | 2.65% | 6.67% | 14/50 | 9.938초 |
| Hybrid 다중 300만 | **2.60%** | **6.25%** | 13/50 | 9.944초 |

[CSV](../../benchmarks/hybrid_summary.csv). 최고 평균 오차 기록은 기존 Portfolio 단일 500만의 2.26%이며 같은 구성의 재측정은 2.69%입니다. 웹 모델 선택기는 Korf50 전체 해결 기록을 평균 오차, P95, 시간 순으로 정렬하고 재측정을 별도로 표시합니다. 추천 모델은 PDB 준비 전에도 기본 선택되며, 빠른 시작은 준비된 작은 PDB를 사용합니다. 대용량 PDB는 사용자 요청 시에만 생성합니다.

## Packed State 및 하한 Bucket 결과 (Korf50)

[실험 #47657714952](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952): 200개 해 경로 검증, 단일 6666 Zero-Aware Direct + Lazy, 3bit PDB, Adaptive Portfolio, 500만 레코드, 보드당 10초.

| 구성 | 해결률 | 평균 오차 | P95 | 최적 길이 일치 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 50/50 | 2.87% | 7.48% | 13/50 | 9.921초 | 5,176,774 |
| Fast State | 50/50 | 2.49% | 6.25% | 14/50 | 9.913초 | 5,930,451 |
| Lower Buckets | 50/50 | 2.68% | 7.34% | 13/50 | 9.892초 | 5,615,408 |
| Combined | 50/50 | **2.26%** | **6.25%** | **15/50** | **9.879초** | **6,427,337** |

결합 방식의 평균 확장 노드는 동일 실험 Baseline보다 24.2% 증가했습니다. 깊이 14까지 218,893개 상태, 728,278개 이동 및 100,000회 무작위 이동 시도 검증을 통과했습니다. 평균 오차 2%, P95 5% 목표는 아직 충족하지 못했습니다. [집계 CSV](../../benchmarks/fast_state_summary.csv) · [원본 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47657714952/artifacts/15991690067).

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --fast-state --bucket-lower --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Potential Search 실험 결과

[실험 #47660554991](https://github.com/Neogr1/24-Puzzle/actions/runs/47660554991): 320회 전체 해결 및 경로 검증, 10초 / 500만 레코드.

| 방식 | Korf50 평균 오차 | Korf50 P95 | 최적 길이 일치 | Stress30 평균 해 길이 | Stress30 평균 오차 상한 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline (Fast All) | **2.11%** | **5.94%** | **15/50** | **100.83** | 11.44% |
| Potential | 4.92% | 10.31% | 9/50 | 104.23 | 14.98% |
| 혼합 | 2.92% | 7.21% | 12/50 | 101.77 | 11.22% |
| 혼합 + 재시작 | 2.70% | 6.19% | 13/50 | 101.63 | **11.09%** |

기존 Baseline이 더 좋은 해 품질을 보였으므로 추천 전략을 유지합니다. Stress30의 실제 최적해는 알려져 있지 않습니다. [Korf CSV](../../benchmarks/potential_summary.csv) · [Stress CSV](../../benchmarks/stress30_summary.csv)

## Weighted OPEN 그룹화 (실험)

`--grouped-open`은 동일한 (g,h) 노드를 버킷에 묶고 비어 있지 않은 버킷마다 가중 힙 항목 하나만 유지합니다. 동일 버킷에서는 기존 최신 ID 우선 규칙을 유지하며, 가중치가 바뀔 때 전체 레코드 대신 버킷 힙을 재구성합니다. 평가 함수, 동점 순서 및 독립적인 허용적 하한 관리는 동일합니다. Potential 순서와는 함께 사용할 수 없으며 기본값은 기존 힙입니다.

[비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-grouped-open.yml)는 Korf50 및 고정 Stress30에서 10초 제한, 기존/그룹화 힙, 500만/800만 레코드를 교차 비교합니다. 큐 순서 일치, 고정 레코드 예산 탐색 일치 및 독립 BFS 거리 검증을 수행합니다. 성능 향상은 실측 결과로 판단합니다.

## 목표 비용 기반 Potential Search (실험)

최초 해 U를 Weighted Search로 찾은 뒤 `--potential`은 OPEN을 h/(U−2−g)로 정렬하고 목표 비용을 초과하는 상태를 후순위로 둡니다. 슬라이딩 퍼즐 해 길이의 홀짝성이 고정되므로 U−2를 개선 목표로 사용합니다. 허용적 하한 관리, 재개방 및 해 경로 검증은 유지합니다. `--potential-mix`는 해 품질 정체에 따라 Potential과 Weighted 순서를 전환합니다. `--stall-restart`는 세 제어 구간 동안 개선이 없고 시간이 충분히 남았을 때 재시작을 허용합니다.

[비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-potential.yml): Korf50과 자체 생성 완전 무작위 풀이 가능 보드 30개(seed 20261206), 동일 10초 / 500만 레코드. 자체 스트레스 세트의 최적해 길이는 알려져 있지 않으므로 해 길이, 증명 가능한 오차 상한, 비교 구성 중 가장 짧은 발견 해 대비 초과분을 측정합니다.

## Packed State 및 하한 Bucket (실험)

`--fast-state`는 두 타일 비트 필드의 XOR로 자식 키를 계산하고 빈칸 위치를 저장하며 재개방 상태의 휴리스틱을 재사용합니다. `--bucket-lower`는 허용적 f값 하한 힙을 정수 빈도 배열로 대체하며 확장 및 상태 갱신 시 빈도를 유지합니다. 가중 탐색 우선순위 큐는 그대로 사용합니다. 웹 고급 설정에서 선택할 수 있습니다. [비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-state.yml).


## Portfolio 및 레코드 한도 비교 (Korf50)

[실험 #47654744973](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973). 300회 탐색과 집계 작업이 성공했으며 모든 해 경로를 독립 재생 검증했습니다. 단일 스레드, 보드당 10초입니다.

| 구성 | 평균 오차 | P95 오차 | 최적해 일치 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block 다중, 300만 | 2.91% | 7.55% | 10/50 | 9.967초 | 4,680,806 |
| Direct + Lazy 다중, 300만 | 2.78% | 6.25% | 10/50 | 9.952초 | 5,408,848 |
| Portfolio 다중, 300만 | 2.58% | **5.94%** | 12/50 | 9.941초 | 5,297,508 |
| Direct + Lazy 다중, 500만 | 2.46% | 6.25% | 13/50 | 9.949초 | 5,244,396 |
| Portfolio 다중, 500만 | 2.72% | 7.34% | 13/50 | 9.963초 | 5,083,710 |
| Portfolio 단일, 500만 | **2.26%** | 6.25% | **15/50** | **9.926초** | 6,082,856 |

모든 구성에서 50개를 해결했습니다. 평균 오차는 단일 분할 500만 Portfolio, P95는 다중 분할 300만 Portfolio가 가장 낮습니다. [집계 CSV](../../benchmarks/portfolio_summary.csv) · [원본 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47654744973/artifacts/15990197622)

평균 오차 기준 최선의 구성:

```sh
./build/puzzle24 bench --pdb 6666 --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --portfolio --nodes 5000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Perimeter 및 경로 결합 (실험)

`--perimeter 10`은 탐색 시간 예산 내에서 목표 상태 주변의 정확한 역방향 BFS 테이블을 생성합니다. 정방향 탐색이 해당 상태에 도달하면 최적 접미 경로를 결합합니다. `--stitch`는 제어 구간마다 기존 최선 경로의 중간 상태를 이미 탐색한 best-g 레코드와 대조합니다. 더 짧은 접두 경로를 발견하고 전체 경로의 재생 검증을 통과한 경우에만 교체합니다. 두 옵션은 Adaptive 탐색에서 사용하며 웹 UI에서 Portfolio와 결합해 실행할 수 있습니다.

[동일 Korf50 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-hybrid.yml)는 단일 분할 500만 Portfolio, 두 기법 각각과 결합, 다중 분할 300만 결합을 비교합니다. DeepCubeA396은 최종 평가용으로 유지합니다.


## 직접 조회 / 지연 평가 결과 (Korf50 및 DeepCubeA100)

[실험 #47652196596](https://github.com/Neogr1/24-Puzzle/actions/runs/47652196596), 탐색 750회 전체 해결. 10초, 300만 레코드 기준입니다.

| 구성 | Korf50 평균 오차 | Korf50 P95 | Korf50 평균 확장 | DeepCubeA100 평균 오차 | DeepCubeA100 P95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Block, 다중 | **2.77%** | 7.34% | 4,133,707 | 1.13% | 4.40% |
| Direct, 다중 | 2.84% | **7.08%** | 4,453,126 | 1.15% | 4.44% |
| Lazy, 다중 | 2.97% | **7.08%** | 4,627,113 | 1.11% | 4.40% |
| Direct + Lazy, 다중 | 2.89% | 7.34% | 4,816,389 | 1.09% | 4.40% |
| Direct + Lazy, 단일 | 3.00% | 7.55% | 5,954,140 | **1.03%** | **4.26%** |

결합 방식은 Block보다 Korf50 평균 확장 노드가 16.5% 많았지만 평균 해 품질은 소폭 악화되었습니다. Direct/Lazy는 선택 옵션을 유지합니다. [전체 지표 CSV](../../benchmarks/direct_zero_summary.csv). 두 데이터셋의 깊이 12 정확성 검증을 통과했습니다.

## Adaptive Portfolio (실험)

`--portfolio --adaptive`는 재시작마다 합법 이동의 확장 순서를 바꾸고, 현재 해 개선 및 하한 증가에 따른 보상과 미탐색 가중치 후보에 대한 탐색 보너스로 가중치 편향을 선택합니다. 알려진 최적해는 사용하지 않습니다. 동일한 10초 제한에서 Portfolio 효과와 300만 → 500만 레코드 확대 효과를 분리 비교합니다. [Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio.yml).


## Zero-Aware 직접 조회 및 지연 평가

실제 6타일 그룹 `0_1_2_5_6_7` (Artifact 15987406168)의 무작위 순열 인덱스·빈칸 위치 조회 300만 회를 비교했습니다.

| 지표 | 블록 인덱스 | 직접 조회 |
| --- | ---: | ---: |
| 조회 시간 | 0.139130초 | 0.096459초 |
| 인덱스 배열 용량 | 190,973,532B | 120,371,260B |

예외가 있는 20,349,395개 순열 인덱스에 총 21,630,269개 레코드가 있습니다. 대부분 예외가 하나뿐이므로 Bitmap Rank와 32bit 단일 레코드 직접 조회를 적용하고, 복수 연결요소 또는 큰 거리값은 별도 배열에 저장합니다. 구축 시 거리 홀짝성을 확인하며 기존 압축 파일을 그대로 사용합니다. 모든 예외 연결요소 및 추가 조회 300만 회에서 기존 값과 일치했습니다. 위 수치는 단일 그룹 조회 실험이며 전체 탐색 속도는 별도 측정합니다.

`--zero-direct`는 직접 조회를 활성화합니다. `--lazy-partitions`는 부모 휴리스틱 값에 1을 더해도 현재 자식 상태의 하한을 넘지 못하는 Zero-Aware 합산값을 조회하지 않습니다. 두 옵션 모두 기존 최댓값을 정확히 유지하며, 지연 평가 옵션은 A*의 자식 평가에 적용됩니다. [Korf50 / DeepCubeA100 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-direct-zero.yml).

```sh
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --zero-direct --lazy-partitions --packed-pdb --adaptive --compact --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## 전체 최적화 비교

[실험 #47547374794](https://github.com/Neogr1/24-Puzzle/actions/runs/47547374794)의 성공한 10개 샤드 Artifact를 직접 집계했습니다. 원래 요약 작업은 실패했습니다. 동일 Korf50, 보드당 10초, 150만 레코드 제한(300만 구성 제외)입니다.

| 방식 | 실제 평균 오차 | P95 오차 | 최적해와 동일 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Adaptive | 4.47% | 9.52% | 6/50 | 10.064초 | 4,812,079 |
| Compact | 3.60% | **7.48%** | 7/50 | 10.005초 | 6,508,927 |
| Compact + 3bit PDB | 3.72% | 7.62% | 7/50 | 10.006초 | 6,066,385 |
| Compact + 3bit PDB (300만) | **3.46%** | 7.69% | **12/50** | 10.007초 | 5,869,285 |
| Compact + 즉시 경로 개선 | 3.52% | 7.62% | 7/50 | 10.003초 | 7,236,412 |

모든 방식에서 50개 보드를 해결했습니다. [집계 CSV](../../benchmarks/optimization_full_summary.csv). 다음 목표는 실제 최적해 대비 평균 오차 2% 이하, P95 5% 이하, 보드당 약 10초입니다. 현재 최선의 구성은 평균 오차 3.46%입니다.

## 추가 최적화 비교 (로컬 진단 실험)

Korf 사례 1, 8, 27의 어려운 입력 3개, 10초, 별도 표시가 없는 경우 150만 레코드 제한. 대표 표본은 아닙니다.

| 방식 | 평균 실제 오차 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: |
| 적응형 | 8.59% | 10.115초 | 4,201,146 |
| Compact 인덱스 | **6.74%** | 10.002초 | 5,886,116 |
| 시간 예약형 경로 개선 | 10.61% | 8.660초 | 3,564,144 |
| Compact + 시간 예약형 경로 개선 | 10.64% | 8.509초 | 4,925,660 |
| Compact + 3bit PDB | **6.74%** | 10.002초 | 5,651,006 |
| Compact + 3bit 6666/55554 | 7.97% | 10.004초 | 4,186,793 |
| Compact + 해 발견 직후 경로 개선 | 7.97% | 10.003초 | 6,656,540 |
| Compact + 3bit PDB (300만 레코드) | **2.75%** | 10.003초 | 5,215,938 |

[측정값](../../benchmarks/optimization_pilot.csv). 3bit PDB는 6666 테이블의 메모리 용량을 510.05MB에서 191.27MB로 줄입니다(탐색 구조 및 로딩 버퍼 제외). 디스크의 기존 압축 파일은 변경하지 않습니다. 시간 예약형 경로 개선은 해 품질이 악화되었으며 남은 시간을 모두 사용하지 않을 수 있습니다. 300만 레코드 구성은 최적해 95, 108, 99회에 대해 각각 99, 108, 103회의 해를 얻었습니다. 전체 50개 검증 후 기본값 변경 여부를 결정합니다.

[전체 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-optimizations.yml)

## Anytime 탐색 재사용

GitHub Actions [실험 #47542921916](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916), 6666, 동일 무작위 보드 10개, 10초 / 150만 레코드.

| 지표 | 재시작 | 재사용 |
| --- | ---: | ---: |
| 해결률 | 10/10 | 10/10 |
| 평균 해 길이 | 109.00 | 109.20 |
| 평균 최적해 하한 | 91.00 | 90.80 |
| 평균 오차 상한 | 18.56% | 19.00% |
| 평균 탐색 시간 | 4.075초 | 3.502초 |
| 평균 확장 노드 | 1,749,281 | 1,482,613 |

[실험 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47542921916/artifacts/15941944100)

## Portfolio epoch restart pilot (2026-12-08)

8M의 5s 개선/10s 악화가 기록 한도에만 결합된 arm/weight/이동 순서 전환 때문인지 검증. 새 opt-in --portfolio-epoch-ms 2500은 incumbent 확보 후 마지막 해 개선 또는 certified lower 증가(혹은 새 workspace) 이후 2500ms 정체, control deadline 도달, 남은 시간≥control interval 및 epoch/2일 때 fresh root restart. incumbent/lower 유지, 기존 capped arm 전환 재사용, 별도 epoch_restarts CSV, 다른 restart/refinement 옵션과 병용 금지. 목표 최적성 보존은 기존 restart invariant에 의존; 실제 통합 검증 대기. 직접 정책 함수 C++20 GCC14.2 -O3 -Wall -Wextra -Werror AMD EPYC 9V74 Linux6.18.64, 1,939,248 입력 조합 및 시뮬레이션 2회 재시작 통과(0.00s, 1536KiB, exit0), /mnt/data/epoch-rd/test.log. 이는 전체 검색 검증 아님. 최초 컴파일은 misleading-indentation 경고로 실패, 줄바꿈 수정 후 통과. [새 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio-epoch.yml): baseline direct5M, gated5/6/7/8M, gated8M+epoch, 5/10s Korf50 및 Stress30 960회, 동일 입력/시간, 교대 순서, RSS/P95/재시작/경로 검사. 신규 후보 미채택, 별도 fresh seed/repeated release 후 결정.

## Epoch/capacity paired 완료 (2026-12-08)

[Run 47943155081](https://github.com/Neogr1/24-Puzzle/actions/runs/47943155081), commit 4121d3b8, artifact 16116299641 SHA256 bba5478e0bdc2d423ecc3efa5161a6ac8ec13d114f5c33de560beeeddd379888 확인. 독립 Python 960/960 replay 및 각 paired ID/board/reference/bounds 검사 통과. [CSV](../../benchmarks/portfolio_epoch_paired_summary.csv). 단일 pinned CPU per shard, 환경/원본 latency/metrics는 artifact. 5s Korf50 baseline/gated5/6/7/8M/epoch8M mean extra 3.40/3.28/3.12/2.60/2.44/2.52, 8M W/T/L 18/32/0. 10s 2.04/2.00/2.12/2.28/2.52/2.12. 10s epoch 개선 vs gated8M 0.40회(재시작 65→77, voluntary 24), worst8→6, 그러나 baseline보다 mean 악화. 10s Stress30 epoch length100.70 vs baseline100.7667, unknown optima. 5s 8M 후보 보존, 10s 일반 채택 보류. 30초 개발 기준 변경에 따라 동일 예산 run 47944662139 결과를 기다린 후 결정. 기본 모델 그대로.

## 30초 Portfolio paired 완료 / 독립 코호트 (2026-12-08)

[Run 47944662139](https://github.com/Neogr1/24-Puzzle/actions/runs/47944662139), artifact 16118527011 SHA256 45eac9954c2fe62a132a2d33e469ab91dcf4d78aecaa4b6348e4917a72d416dc 확인. 직접 320/320 replay, paired ID/board/reference/bounds 검증. 30초 Korf50 baseline/gated5m/gated8m/epoch8m mean extra 1.80/1.76/1.60/1.76, exact19/19/23/20, worst6 공통, RSS965.398/689.078/721.215/721.887MiB. gated8m W/T/L6/42/2, restarts426→253. Stress30 평균 길이100.50/100.50/100.433/100.567, gated8m W/T/L2/27/1, 실제 최적 미상. [CSV](../../benchmarks/portfolio_30s_paired_summary.csv). 반복/독립 검증 전 추천 모델 유지. 단일 pinned CPU per shard, 환경 원본 artifact.

[새 독립 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fresh-30s.yml): seed0x24D0812로 uniform40 및 MD≥86 조건부 uniform40 (hard proxy, 실제 최적 거리 미상, 난이도 보장 아님) 미리 생성/manifest/SHA 고정, 기존 공개/OwnUniform/자체 exact 레이블 및 roots 제외, 두 모드 동일 입력 160회 30초, base5M vs gated8M. 기존 30초 Korf50 튜닝 데이터와 분리하고 학습에 사용하지 않음. 로컬 fixture: 647개 이전 평가 보드/goal 제외, 2회 재생성 동일, uniform MD mean77.45/high MD89.65, high MD 377회 rejection sampling, 실제 CI는 추가 own-exact 제외. 신규 결과 대기, learned ranking과 독립 진행.

## 독립 30초 paired 완료 (2026-12-08)

Run 47951044442, artifact 16119773862 SHA-256 79664f881da15579011f8caab4fef52f32e573456fe7239e377b4abcaecae629; 160/160 replay, paired IDs/boards/references/bounds checked. 30s uniform40 baseline→gated8m mean length105.25→104.70, W/T/L10/29/1, gap upper10.630→9.579%, RSS966.844→699.492MiB. High-MD40 mean117.80→116.70, W/T/L15/25/0, gap upper13.018→11.657%, RSS965.918→721.297MiB, restarts361→213. Unknown optima.
고MD는 난이도 proxy이며 실제 최적 길이 미확인. [CSV](../../benchmarks/fresh_30s_paired_summary.csv). Gated8M을 동결 평가 후보로 선택, 기존 champion 및 실행 기본값 유지. [전체 646회 평가](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-gated8m-quality-30s.yml) 동일 DeepCubeA496/Korf50/OwnUniform100 및 30초, 별도 runner이므로 baseline 재측정 차이 유의. 모델 튜닝 금지, 정확 길이 및 tail, RSS, 재생 검증 후 채택 판단.

## 30초 추가 레코드 한도 비교 (2026-12-08)

Gated8M peak RSS 약723MiB, 목표 2GiB 이내에서 12M/16M의 탐색 세대 정보 보존 효과를 독립적으로 검사. [240회 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-capacity-30s.yml), Gated8M/12M/16M, Korf50/Stress30 30초 동일 입력, 교대 순서, 동일 PDB 및 portfolio 정책, fingerprint index 미사용. RSS는 실측 전 미확정; 2GiB 초과 및 tail 악화 후보 미채택. 기본값 변경 없음.

## 레코드 한도 및 분기율 (2026-12-08)

Run 47987621365 artifact16137132212 SHA256 db5f09d49f288b4bbb689e41f06e4651dfb5960467a33c2082dc4e0f00d957b8, independently verified, replay240/240, paired IDs/boards/references/bounds. Korf50 8/12/16M exact23/24/25, mean extra1.56/1.36/1.36, worst6/4/4, W/T/L12M6/41/3,16M5/43/2, restarts242/151/102, RSS721.754/1016.203/1030.062MiB. Stress30 mean100.30/100.1667/100.1667, both2/28/0, unknown optima.
[CSV](../../benchmarks/capacity_30s_summary.csv). 16M 동결 평가 후보 선정. [전체 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-capacity-full-branch-30s.yml) 8M/16M 30초 동일 입력 DeepCubeA496/Korf50/OwnUniform100 총1292회, 20 shard 교대 순서, 양쪽 동일 --branch-stats. 현재 추천8M 유지. Fast Fusion run47990367080 유지. 

신규 --branch-stats: 실제 forward 완료 확장마다 degree/역행/중복/하한 가지치기/신규·better-g 삽입 계측, 최초 incumbent 전후 및 전체를 구분. root 삽입, stale pop, 보조 탐색 제외; 재시작 반복 포함. 가중 평균 및 회계식 검증, 옛 CSV는 null. uniform blank 이론 degree3.2, 비루트 비역행2.2 (실측 아님). 직접 C++20 GCC -O3 -Wall -Wextra -Werror: degree25개 및 가능한 분류911개, 불완전 분류 검출, wall0.00s RSS1536KiB. 실제 통합 및 계측 overhead 검증 대기, 과거 결과로 분기율 추정하지 않음. [규격](../../benchmarks/PROTOCOL_V2.md).

## 대형 탐색 레코드 사전 예약 (2026-12-08)

Record 크기32B, compact index는 cap*1.5+1 이상 2의 거듭제곱 슬롯(4B/slot). 16M/20M index128MiB, 24M index256MiB. 기존 vector는 1M에서 기하 성장, 16M 초과시 32M capacity 및 이전/새 배열 동시 할당으로 순간 peak 발생. Opt-in --reserve-records는 adaptive compact, no reclaim, <=24M에서 exact cap reserve; 기존 기본값은 유지. 새 검색 generation별 reserve, OS 실제 RSS는 touch/allocator에 따라 달라짐. PDB/OPEN/기타 메모리 제외한 모델 계산과 실측을 구분.

직접 로컬 GCC C++20 -O3 -Wall -Wextra -Werror, single process, 32B synthetic record fill 6회: 16M peak501600→501504KiB, 20M1001444→626560, 24M1001440→751616, checksum 모두 동일, 24M fill+checksum0.568243→0.224581s. 각 모드 1회, PDB/OPEN/해시 테이블 미포함, 실제 탐색 속도 결론 아님. [CSV](../../benchmarks/record_reserve_micro.csv), [code](../../tests/record_reserve_pilot.cpp), local /mnt/data/capacity-reserve-rd. [400회 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-capacity-reserve-30s.yml) 기준16M/예약16M/20M/24M/예약16M+lazy fusion, Korf50+Stress30, 30s, all branch stats, 5 shard counterbalance. 동일 cap 예약 효과 분리, 16M fusion 효과 확인. 실제 RSS<=2GiB 및 quality/coverage/replay 검증 전 채택 없음; hard memory limit 미설정, RSS는 측정 후 gate. 별도 profiling overhead 연구 미완료.

## 24-byte exact search records (2026-12-08)

32-byte original record contains 128-bit storage for 125-bit board key (hi bits61..63 unused), uint32 parent/g, uint16 h, move/open/blank, 3-byte optional root tracker. New exact 24-byte layout: key retains all 125 board bits, high three unused bits hold low blank bits; meta64 parent25 (all ones maps to UINT32_MAX root), g25 (immutable predecessor chain g<=record ID), h9, move2 (root decoded255), open1, high blank2. No probabilistic key, canonical key() masks all metadata before hash/equality/unpack/moved_key. h<=511, g/parent/blank checked, no silent truncation. Packed layout rejects root tracker and lazy dual plus other incompatible experiments. Opt-in --packed-records --reserve-records, <=32M. h overflow fails explicitly, not fallback. Templated workspace preserves uncompressed layout and avoids per-access runtime dispatch. Nonadaptive/reuse path retains full layout. Existing user defaults unchanged. New packed24M and packed32M are evaluation candidates only.

Local C++20 GCC -O3 -Wall -Wextra -Werror, 2M field roundtrip/mutation comparisons, nine rejected invalid inputs, 0 failures, wall0.03s RSS1664KiB. Six single-process synthetic reserved-array fills with complete readback/mutation/checksum, 16/24/32M, peak RSS 501504→376576,751616→564096,1001600→751616KiB. No PDB/OPEN/index included, not full solver latency. [CSV](../../benchmarks/record24_micro.csv), [test](../../tests/record24_test.cpp). Local /mnt/data/record24-rd. 24B records save 8 bytes per record (244.14MiB at32M), index 256MiB at32M; measured whole solver RSS pending. [Paired workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-record24-30s.yml) reserved full16M/full24M/packed24M/packed32M, 320 searches Korf50+Stress30, all branch stats, 30s counterbalanced; same-cap comparison separates representation from capacity. Actual workspace deterministic LC test across 128 random walks, compare statuses/path/lower/expansion/branch counters and capacity stops under fixed weights without deadline. Full integration pending CI; old 400-search run48014881772 preserved. No hard memory limit; reject candidates exceeding 2GiB RSS.

한글 요약: 상태 Key는 손실 없이 유지하고 빈칸 정보를 기존 미사용 3비트와 metadata로 분할. 범위 초과는 명시적 실패. 기존32B와 동일 cap을 비교하고 32M까지 검증. 로컬 테스트는 합성 레코드이며 실제 솔버 정확성/성능은 CI 대기.

## Completed reserve and packed record comparisons (2026-12-08)

Run48014881772 artifact16148739950 SHA256 557fe3c366eaa23f04b204b95b2ac1f91bf15b94c2acfd2840f40dbfa0c6383c; run48019469034 artifact16150703830 SHA256 e8a95646e57476a2b3f941142e559a5634764356948701be677ceeff0cb879d6. Both verified locally, 720/720 independent replay, paired case/board/ref, lower<=ref<=path (known), proof flags and branching accounting. Reserve experiment Korf50 baseline/res16/res20/res24/lazy16 exact28/27/25/26/27, extra1.24/1.24/1.36/1.28/1.16, worst4 all, RSS1027.547/1021.559/1154.512/1417.355/1018.789MiB, Stress30 lengths100.033/100.033/100.30/100.50/100.033. Packed experiment Korf50 baseline reserved16/full24/packed24/packed32 exact25/27/27/28, extra1.36/1.16/1.20/1.16, worst4 all, restarts103/60/61/43, RSS1022.949/1418.762/1235.449/1431.344MiB, enqueued/exp1.83553/1.79819/1.79692/1.77277. Stress30 length100.10/100.433/100.233/100.033 (unknown optima). Packed workspace LC deterministic 128 boards,272 comparisons,230453 expansions,99 solved,59 capacity stops passed. [Reserve CSV](../../benchmarks/reserve_capacity_30s_summary.csv), [Packed CSV](../../benchmarks/record24_30s_summary.csv). Packed32M frozen candidate, [full 1292 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-packed32-full-30s.yml) original unreserved16M vs reserved packed32M, 646 boards each, 30s, same branch profiling, 20 shards; comparison of total configurations, not pure representation. No default change. Public corpus evaluation is not independent generalization.

## 25-bit ID / 7-bit fingerprint index

Packed records limit32M leaves seven high bits in a uint32 slot; none=UINT32_MAX cannot collide because ID<32000000<2^25-1. Always compare exact canonical board key on tag match; collision only costs probes, no false pruning. Mode1 same power-of-two slots, mode2 cap+cap/2+1 slots, home=floor(uint32(hash)*n/2^32), linear wrap. High seven tag bits independent of low32 home bits under uniform hash. At32M mode2 48,000,001 slots vs67,108,864, 183.105 vs256MiB, 72.895MiB saved (index only); higher load ~2/3 vs .477. Opt-in --packed-index 1|2 requires packed records, 64-bit, exact keys, old modes preserved. Local C++20 GCC -O3 -Wall -Wextra -Werror, 2M synthetic keys, 2M inserts +2M hits +2M misses per mode, equal checksum, forced identical hash and wrap/sentinel pass. Baseline/tagged/dense full key checks6458479/2035136/2093170, probes10458479/10458479/18010782, insertion0.106379/0.108553/0.146683s, lookup0.344397/0.238194/0.333950s. Total wall1.30s peak RSS57200KiB across sequential modes (not individual). Synthetic timings single process, not real solver speed. [CSV](../../benchmarks/packed_index_micro.csv). Actual workspace test extended to compare all modes on same search states, [240 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-packed-index-30s.yml), baseline/tagged/dense packed32M, 30s, Korf50+Stress30, branch profiling. Integration pending. No hard runtime RSS limit; reject over2GiB.

한글 요약: packed32M 동결 평가와 packed-index 두 가지 독립 실험을 병행. 32M 동일 용량에서 인덱스 효과 분리, 16M 공식 추천 유지. 실제 전체 평가 및 통합 검증 전 채택하지 않는다.

## Completed packed index and rank-based frontier recovery (2026-12-08)

[Run48029154770](https://github.com/Neogr1/24-Puzzle/actions/runs/48029154770), artifact16155576208 SHA256 c81a25170b7284aeceac57254ef52cb9390bc9b511285be704b93a82dd04133f, independently checked; 240/240 replay and branch accounting passed. Korf50 baseline/tagged/dense exact28 all, extra1.12 all, W/T/L0/50/0, mean expansions22476047/23927520/23847604, RSS1433.164/1435.168/1360.602MiB. Stress30 all paths equal length per case, mean100.033, unknown optima. LC workspace test128 boards/272 comparisons/230453 expansions/99 solved/59 capacity stops passed for all representations/index modes. CI 2M synthetic lookup0.225559/0.183049/0.266226s. [CSV](../../benchmarks/packed_index_30s_summary.csv). Dense is resource-efficient follow-up candidate, not a quality promotion; official packed32M without index remains. More expansions alone does not prove better paths.

New packed rank reclamation preserves every live record with g+h<U plus its immutable ancestor chain. Reverse pass marks bits; forward prefix popcount maps old ID to new exactly; compact in place, release old grouped OPEN before rebuilding exact best-g/OPEN/lower buckets, preserve ID order. Forgotten closed entries can cause extra expansion, not loss of improving frontier. Old reclaim at 5M/10s had weaker quality; this is a new test at32M, not an assumed improvement. At32M remap bytes128000000→6000004 (95.31% reduction for temporary remap only). Local GCC C++20 -O3 -Wall -Wextra -Werror: synthetic 32M predecessor DAG, full mark comparison and 5664807 retained rank/parent comparisons, zero mismatches; mark+seal0.128512s, total wall0.95s RSS288640KiB (includes reference map and synthetic arrays). [CSV](../../benchmarks/rank_keep_micro.csv). Source/tests and existing mapping equivalence CI pending. Opt-in --packed-reclaim-percent 20|40 at capacity after incumbent with >3s remaining, read-only marking can abort before commit; atomic rebuild can overrun deadline (measure P95/maximum, do not claim hard real-time). Minimum free fraction, otherwise restart. New counters reclaim_attempts/reclaim_seconds, existing reclaims/reclaimed. [240 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-packed-reclaim-30s.yml) dense32M control vs ranked20/40, Korf50/Stress30, all branch stats, same 30s. No default change; measured RSS/quality gate before adoption. No direct local full-solver integration test; CI test compares old map vs new rank on 256 LC walks including successful reclaim and abort.

한글 요약: 32M에서 탐색 재시작 대신 경로를 보존하는 rank 회수 실험을 시작. 합성 DAG 검증과 실제 솔버 검증은 구분한다.

## Grouped potential ordering (2026-12-08)

Previous per-record potential ordering at 5M/10s was rejected. Revisit only with packed32M and grouped OPEN, because every record in a (g,h) bucket shares the same priority. After the first incumbent U, set B=U-2 (fixed path parity), priority=h/(B-g) when g+h<=B, zero for eligible goals, infinity otherwise. Preserve independent admissible lower, pruning, reopen and incumbent. Grouped tie policy (score,h,g,descending ID) remains, so infinite-score or goal ties can differ from old per-record (score,h,descending ID); no claim of identical old search ordering. Grouped reweight touches buckets, not records. Weighted mode unchanged. --grouped-potential 1 always after incumbent; 2 uses existing two-control-interval alternating stagnation rule; initial first-solution search unchanged; packed portfolio only, no reclaim. Counter potential_intervals/potential_expanded records exposure. No tuning on DeepCubeA496. Local C++20 GCC14.2 -O3 -Wall -Wextra -Werror Intel Xeon Platinum8573C: synthetic queue 40000 exact pop matches against independent (f,h,g,id) oracle over80 mixed reweight/push/pop stages, 1M nodes/20800 buckets/40 reweights compare full heap construction0.805693s vs grouped0.0117478s, same top each time, wall0.91s RSS45392KiB. Local copy of GroupedOpen with sampled_tie stub (unused in these tests); actual repository CMake test runs real header, not yet completed. Micro excludes PDB, search, insertion/pop timing and old heap stale filtering; no whole-solver speed claim. [CSV](../../benchmarks/grouped_potential_micro.csv), [test](../../tests/grouped_potential_test.cpp). [240 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-grouped-potential-30s.yml) dense32M baseline vs always/mix, same Korf50/Stress30 30s and branch profile, workspace LC 128 boards full-vs-packed/dense under switching, replay/branch/lower and capacity. Existing ranked reclaim run48048355578 still running at commit; preserve it. No default or recommendation change. 

한글 요약: 기존 potential은 품질이 약했지만 OPEN 전체 재정렬 비용을 없애고 큰 workspace에서 재검증. 하한은 변경하지 않고 탐색 순서만 변경한다. 결과 전 채택 금지.

## Reclaim and grouped potential completed (2026-12-08)

Reclaim run48048355578 artifact16164790132 SHA256 6a70ec4bd9cb9002b867156a55512e5fee3e057b9cbb7b5761039abd29042477; potential run48051765560 artifact16165488935 SHA256 2aaf09c50658d6b3af4f102c635982feb7788d3366fee64b32d9002e5ce5ca1c. Both independently checked; 480/480 replay, matched board/ID/reference, certificate/lower/length, branch accounting and expansions equal. [CSV](../../benchmarks/reclaim_potential_30s_summary.csv). Reclaim Korf50 baseline/20/40 exact27/30/29, mean extra1.16/0.92/1.08, worst4 all, restart44/10/20, enqueued/exp1.76498/1.72275/1.73657, RSS1356.938/1371.160/1362.496MiB, W/T/L6/44/0 and2/48/0. Reclaim20 46 attempts/41 successful, 578718694 reclaimed records across50 searches, total79.342895s reclaim cost, mean1.587s per input, max30.080295s vs baseline30.060495; both 46/50 above strict30s. Stress30 mean length100.10/99.9667/99.9667, unknown optimum, both W/T/L2/28/0. Workspace256 boards/647 comparisons/40 successful reclaims/112 aborts/200 solved passed. Actual grouped potential baseline/always/mix exact28/19/26, mean extra1.12/3.04/1.24, worst4/10/4, enqueued/exp1.76648/2.00975/1.97898, bound prune18.77/5.46/7.03%; Stress30 mean100.033/102.50/100.433. Reject potential and mix for quality. Grouped queue micro CI40 reweights0.939078→0.0114083s, workspace128 boards264 comparisons passed. These are separate paired runs, no cross-run latency claim.

Freeze Dense32M+Reclaim20 candidate: [1938 searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim-full-30s.yml) current original packed32M, dense32M and dense32M+reclaim20, each646 boards, same30s and branch stats, 20 counterbalanced shards. Separate effects of index and reclaim. No strict real-time guarantee, report overrun separately, preserve recommendation until full validation. Existing default unchanged. No tuning on individual DeepCubeA496 cases.

한글 요약: Reclaim20이 해 품질·재시작·분기율 개선, Potential은 악화. 기존 추천은 전체 검증 후 변경.

## OPEN cache pilot and explicit resource metrics (2026-12-08)

Independent experimental copy of GroupedOpen uses stable unordered_map value pointers for top/pop/prefer, with exact same heap ordering and sampled tie; no solver integration. Local GCC C++20 -O3 -Wall -Wextra -Werror, seed241209, 2000008 mixed operations, 890439 pop comparisons, 8 full clears, exact matching state checks and checksum489062343416. Six alternating repeats, median baseline0.3795265s vs cached0.375147s (1.154% reduction); two repeats favored baseline. Wall5.34s RSS67156KiB for entire experiment including operation tape and both queues. Pointer added to both pilot layouts; this does not compare to the exact old memory layout. First exploratory pass without releasing map bucket capacity yielded larger apparent improvement; full-release repeated pilot is the reported result. Defer integration; preserve [pilot source](../../tests/pilots/cached_open_pilot.cpp) and [raw CSV](../../benchmarks/cached_open_micro.csv). Build g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/pilots/cached_open_pilot.cpp -o /tmp/cached_open_pilot.

Benchmark diagnostics: strict deadline, historical +250ms tolerance, max overrun, weighted expansions/s, full resource coverage, 30s Phase A quality and resource gates separately. Local Python 12 unit tests passed before additional partial-resource check, CI pending. Recompute original paired run48029154659 DeepCubeA496: gated16M strict351/496, packed32M315/496, both >250ms zero, max overrun .157509/.097140s. This corrects interpretation of '30s' as a target rather than exact hard runtime limit. [Branch profiling overhead pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-branch-overhead-30s.yml) packed32M same cap off/on, 100 searches on full Korf50, max-parallel2 to limit runner competition; no result yet. Existing full reclaim run48058337885 and hard cohort48058337887 not cancelled. Official recommendation unchanged.

한글 요약: 주소 재사용은 실제 솔버 미통합. 시간 초과와 메모리 기준 및 계측 비용을 명확히 분리해 보고.

## Branch profiling overhead completed (2026-12-08)

Run48064565779 artifact16173485039 SHA256 eeca0497b9c4ec8f722244860f47116bad0e36d94cc7b413b503711ee4ceb9f8 verified. Independent replay100/100 and on-mode branch identity. Korf50 packed32M off/on exact28/28, extra1.12/1.12, W/T/L0/50/0, expansions/s848217.44/850883.28, mean seconds28.663534/28.636864, peak RSS1430.422/1430.965MiB, both 44 restarts, 46 strict overruns and zero >250ms. No observed throughput penalty in this one paired run, +0.31% may be noise, not evidence of intrinsic acceleration. Retain profiling in research comparisons. [CSV](../../benchmarks/branch_overhead_30s_summary.csv).

계측 실험 결과 동일 해 길이, 비용 0이라고 단정하지 않음.

## Single-pass ranked reclaim rebuild (2026-12-09)

Rechecked original full reclaim artifact16171175429: DeepCubeA496 reclaim20 attempted269, succeeded219, freed2,939,855,898 total records, total432.374712s; Korf50 attempts47/success42; OwnUniform100 attempts97/success82. Failed attempts include deadline and minimum-free rejection; no per-attempt failure reason recorded, so cannot attribute all to threshold. Existing two-pass rebuild reconstructs best-g slots, then scans records and performs exact lookup for every live OPEN. In compact mode each live record is already the unique best-g version; a lower-g replacement closes the old record. Stable ascending new ID order preserves per-bucket LIFO. Single-pass rebuild inserts index and live OPEN/counts in one scan after compaction, checks live supersession/nonbest errors explicitly, leaves old path/mark/deadline logic unchanged. Opt-in --packed-reclaim-single-pass requires packed ranked reclaim. Default unchanged.

Local synthetic C++20 -O3 -Wall -Wextra -Werror, 6,000,000 24-byte mock records, 4M distinct keys with 2M better-g replacements and 1,334,860 live records. Compare full slot arrays, OPEN insertion order and f counts exactly; four alternating timed repeats, checksums13928389592344323678 all equal. Old/new probes9,758,501/7,887,902; median0.4152535/0.317297s, 23.59% time reduction. Whole micro wall4.09s peak RSS263340KiB, includes both tables and data. Mock hashes and OPEN vector only, not actual GroupedOpen heap, not full reclaim or solver speed. [Raw CSV](../../benchmarks/reclaim_rebuild_micro.csv), [pilot](../../tests/pilots/reclaim_rebuild_pilot.cpp). Actual packed workspace test compares two-pass vs single-pass with deterministic LC, replay/lower/branch counters and abort behavior. [240 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim-rebuild-30s.yml) existing reclaim20 vs single20 and single10 on Korf50/Stress30, same dense32M, 30s and branch stats. Threshold10 is a fixed exploratory candidate to test more frequent reuse, may worsen cost; no adaptive threshold claim. Actual solver build, correctness, latency and quality pending. Preserve existing hard rank run48092738284 and official research recommendation. No hard deadline guarantee.

한글 요약: 회수 이후 해시 구축과 OPEN 복구를 결합, 동일 해 탐색 순서 보존을 검증할 예정. 합성 미세 벤치와 실제 탐색을 분리.

## Retired CLOSED prefix cache (2026-12-09)

Successful rank reclaim preserves all live improving OPEN and their ancestors, but forgets other closed prefixes. Cache exact canonical Key and its old g for discarded non-OPEN records only. A closed prefix has already been expanded, safely bound-pruned, completed, or superseded by a better-g path. All still-improving frontier witnesses remain; bounds only tighten and immediate inverse leads back to a shorter prefix. Consequently a new arrival at the same state with g>=cached g is dominated within the same workspace. If a cache entry is evicted by collision, only duplicate suppression is lost. Never reuse this cache across a full restart or cache an unexpanded improving OPEN record. Cache update only after the read-only mark/threshold/deadline checks succeed. Probe only on primary index miss after successful reclaim; exact key comparison, no fingerprint-only pruning. Count cached duplicate as ordinary duplicate in branch accounting, with separate retired_hits/writes/replacements. Opt-in --retired-g-bits 20|22, 24/96MiB on 64-bit 24B entries; plain packed ranked reclaim only, no rank experiments. Runtime defaults unchanged. Integration proof relies on complete expansion at capacity boundary and invariant that retained improving frontier is complete; no change to lower-bound function. Verify exact shallow roots separately.

Local GCC C++20 -O3 -Wall -Wextra -Werror exact-key synthetic test: 2M remember operations, 4M additional queries plus 2M immediate post-insert reads, 992096 sampled hits, 1300904 changed entries, 957149 collision replacements, 65536 slots/1572864 bytes, zero false hits or invented smaller g values. Elapsed0.301985s, total wall0.30s peakRSS10704KiB including oracle map. [CSV](../../benchmarks/retired_g_micro.csv). This validates cache mechanics, not solver soundness or speed. Actual workspace CI test uses 320 walks, independent MD-pruned exact DFS on 64 walks of length12..24, remaining 256 harder walks replay/counter/abort checks, exact bound and exhaustion checks when oracle known. [240 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-retired-g-30s.yml) current two-pass Reclaim20 vs same plus cache20/22, Korf50/Stress30, branch stats, 30s. Measure quality, memory and actual hits, not assume improvement. Single-pass trial48098441229 remains separate. No integration result yet.

한글 요약: 회수에서 제거된 CLOSED 상태의 정확한 Key와 g만 보존. 같은 workspace에서만 사용하고 전체 재시작에서는 폐기. 실제 정확성/품질은 통합 검사 후 판단.

## Completed reclaim rebuild and retired cache pilots; rearm on reclaim (2026-12-09)

Run48098441229 artifact16188245430 SHA256 eefa117f4a8cae180576042dd57498c6a15dc4f3a93f29035e0c35e71a82376f; run48099919495 artifact16188141661 SHA256 556ab6f888c7931e38607b2b0a0375dc9c3f8555195913da271559de25eb7c91. Both downloaded and independently verified SHA256 and all 480 path replays, matched input/reference IDs, lower/upper and certificate consistency, branch identities and total expansion equality. [CSV](../../benchmarks/reclaim_retired_30s_summary.csv). Single-pass Korf50 baseline/single20/single10 exact31 each, mean extra.92/.88/.92, worst4 all, total reclaim seconds76.033221/58.310123/68.320414, reclaims37/38/43, attempts42/43/47, restarts17/14/16, W/T/L single20 1/49/0, single10 0/50/0. Stress30 all lengths equal per board. Workspace equivalence PASS256 boards/647 checks/40 successful reclaims/112 aborts. Single20 total reclaim cost reduction23.31% includes attempts (not isolated per-success cost). Freeze single20 for [1292 full paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-single-reclaim-full-30s.yml) vs original two-pass reclaim20, all 646 boards each, 30s, branch stats, same cap/index. No promotion before full validation.

Retired cache Korf50 baseline/cache20/cache22 exact30 each, extra.92/.96/.96, W/T/L0/49/1 for both. Cache20/22 hits301852/492296, writes455091988/432237705, total reclaim cost78.818207→93.69184/97.630123s. Stress30 all equal lengths. Workspace PASS320 boards, 64 independent exact oracles, 749 calls, 233 solved, 160 certified, 49 reclaims, 119 hits, 55937 writes, 122 aborts. Reject for quality/cost; retain opt-in code. No claim of global proof from shallow tests.

Current portfolio UCB arm selection runs on full restart, not successful reclaim; fewer restarts can reduce strategy changes. New opt-in --reclaim-reweight uses the same six-arm scores and existing target/bias formula but also switches immediately after successful reclaim, retaining OPEN and incumbent. No changes to admissible bound, pruning, capacity or initial search. No claim of UCB optimality (rewards are per control interval, variable duration). Existing selection factored into portfolio_arm.hpp; local GCC C++20 -O3 -Wall -Wextra -Werror PASS100010 tests (100k fixed-seed randomized states vs old inline selection, eight trigger combinations, two empty-arm tie cases). Not a full-solver test. Counter reclaim_arm_switches counts switches on successful reclaim only. [160 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-reclaim-reweight-30s.yml) single20 vs rearm, Korf50/Stress30, 30s, same branch instrumentation. No default change. Actual quality, timing, reweight and replay pending CI. Current recommended Dense32M+Reclaim20 unchanged. Public corpus is repeatedly reused and not independent generalization.

한글 요약: single20 회수 비용 감소, 전체 평가 동결. CLOSED 캐시는 관리 비용 때문에 미채택. 회수 시 기존 UCB arm을 재선택하는 후보 검증 시작.

## Full single-pass and rearm results; wide 24-byte capacity (2026-12-09)

Run48107017730 artifact16193906651 SHA256 b172a1f4fafd1323917a72f8d4fece98e5637107809238c3b47102dd97e2fb11; run48107017690 artifact16188579747 SHA256 d7cda959a614a7b8ba048aad35298f4149f5935915a6594e4b0292df36c44eb6. Independently verified local ZIP SHA256, 1452/1452 path replay, paired boards/reference/IDs, lower/certificate consistency and branch accounting. DeepCubeA496 two-pass/single20 exact431/432, certified181 both, mean extra .282258/.274194, mean time22.944178/22.959800, peak RSS1372.965/1378.438MiB, reclaims205/204, reclaim total430.46725/325.726334s (-24.33%), W/T/L2/494/0. Korf50 exact29 both, mean extra1.04 both, own uniform length102.78→102.76 (unknown optima), certified8→7. Overall W/T/L3/643/0. Single20 reduces reclaim cost; keep old research recommendation (87.90% historical best, not attained here), use single20 as capacity pilot control. Rearm Korf50 exact29→28 extra1→1.12 W/T/L0/47/3, stress99.9667→100.0333 W/T/L0/29/1, switches35/19. Reject rearm. [CSV](../../benchmarks/single_rearm_30s_summary.csv).

New opt-in --wide-records, explicit separate 26-bit parent/index ID, 24-bit g (max16777215, fail on overflow), unchanged exact 125-bit key/h9/blank5/move2/open1 and 24-byte record. Dense index uses 6-bit tag, exact Key match, sentinel UINT32_MAX cannot alias IDs<48M. Original 25-bit ID/25-bit g and 7-bit tag retained as default template instantiation; wide only with dense single-pass ranked reclaim, no ranking/cache/rearm/potential. Capacity cap48M, rank bitset limit48M, unchanged 32-bit IDs and OPEN buckets. No silent truncation; theoretical path g limit is narrower than old layout. Local GCC C++20 -O3 -Wall -Wextra -Werror standalone copy of new record/index templates: PASS 3000000 field/index/mutation comparisons, 3 overflow rejection cases, 24 bytes. Full synthetic allocation and readback of all 32/40/48M records and occupied index words, initialized index 48/60/72M+1 slots; process peak RSS939008/1173376/1407872 KiB, fill+check .706374/.707640/.912151s. These are arrays only, no PDB/OPEN/reclaim; not a full solver memory result. [CSV](../../benchmarks/wide_record_micro.csv). Workspace CI compares old/new layout with identical cap and single-pass reclaim, paths/lower/branch counts. [320-search pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-wide-capacity-30s.yml) narrow32 vs wide32 (layout/tag control), wide40, wide48, Korf50/Stress30, 30s paired; additional rank48 audit. Whole-process RSS <=2GiB measured post-run, not enforced limit. Actual integration and performance pending. No runtime default change.

한글 요약: Single20 비용 개선, Rearm 미채택. 24B 유지한 26bit ID 방식으로 40/48M 후보 검증. 실제 솔버 RSS 및 품질 확인 전 채택 금지.

## Wide capacity pilot completed (2026-12-09)

Run48183359029 artifact16230486888 SHA256 e119c82f6bdb0e20ec28fefacf5e9270ee6c93507ca5c8230d239f19232b276f verified by local sha256sum and zip integrity check. Independent CSV replay320/320, unique IDs within each mode, paired board/reference matching, lower<=reference<=length where known, certificate equality, branch accounting and expansion sum checks passed. Korf50 baseline/wide32/wide40/wide48 exact30/30/29/30, mean extra1/1/1/.92, worst4 all, certified4 all, restarts12/11/31/1, reclaims39/40/2/0, max RSS1377.391/1372.531/1608.793/1854.031MiB; wide48 W/T/L2/48/0. Stress30 all mean99.9667 and all per-board lengths equal, unknown optima, wide48 peak RSS1867.367MiB, restart1, reclaims0. Full pilot maximum seconds30.119324 (wide40 stress), no >250ms overruns. Wide48 memory margin180.633MiB on these measured processes, not a guaranteed bound. CI workspace PASS256 boards/647 checks/40 reclaims/112 aborts/200 solved; 3M record checks/3 rejected; rank48 audit8492618 exact retained ranks, 9000004 bytes vs192000000 map. [CSV](../../benchmarks/wide_capacity_30s_summary.csv).

Freeze wide48 for [1938 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-wide-full-30s.yml), original reclaim20 vs narrow single20 vs wide48, 646 boards each, 20 shards, 30s, same branch profiling. This separates prior rebuild effect from capacity; current recommendation unchanged until quality and resource gates evaluated. Also register [fresh capacity validation](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-wide-fresh-30s.yml): fixed seed0x24D1209, 40 uniform and 40 MD>=86 solvable states, unknown optima, excludes public/own benchmark states, old+hard roots and exported labels, earlier fresh80 and prior stress30. Deterministic regeneration and checksums before solving. Compare narrow single20 32M vs wide44 and wide48, 240 searches, same 30s and branch stats. 44M exploratory alternative to preserve more memory headroom. Generator and workflows registered; fresh cohort generation, exclusion validation, and actual solving pending CI, no local fresh-result claim. Do not use fresh data for training; no exact rate claim on unknown optima. No runtime default change.

한글 요약: wide48 후보 전체 평가와 새 seed 검증을 분리. 44M은 메모리 여유 대안. 신규 데이터 생성/실험은 CI 대기.

## Completed wide full/fresh evaluation; fixed post-incumbent weight pilot (2026-12-09)

Run48213491892 artifact16246545226 SHA256 142576e2d6b4476aac69f6394695e9294b9391e3351cb9464d35a58359ab1cc9; run48213491858 artifact16246342451 SHA256 2f58c55b5d76b02468578d2d1375d8640bbe54fc9829e1b2c41a215f98af956f. Actual local Python independent SHA256, ZIP integrity, all2178 path replays, case coverage, matched board/reference, bound/certificate consistency and branch identities/expansion totals. Fresh manifest hashes and exact input board mapping match; no overlap among the five evaluated corpora (fresh generator separately checked old/hard roots/labels and prior corpora in successful CI). DeepCubeA496 reclaim20/single20/wide48 exact434/436/435, mean extra.266129/.258065/.262097, certified183/184/182, mean time22.772399/22.764530/22.813060s, RSS1380.898/1377.848/1877.398MiB, reclaims209/211/3, reclaim seconds428.284383/327.003093/7.790865, W/T/L vs reclaim20 single2/494/0, wide3/491/2. Wide vs single2/491/3. Korf50 all exact30 and extra.96; OwnUniform100 mean102.76/102.72/102.70 unknown optima. Fresh uniform40 mean102.175 all, highMD40 mean115.075 all, all80 per-board lengths identical, max RSS1370.570/1734.406/1856.398MiB, reclaims69/13/0. Fresh manifest MD mean75.475/89.275 and hashes 5b2bebb4de00765f970e0cbf4f9c4fe3f71f8abe4726f61f777bca2e461020dc / c4d20e655ca6df909b790185005215bd0f861bcaa2a644db34130fdaec5f4942. No >250ms overruns in these runs; strict overruns reported. Do not promote wide capacity: near-zero reclaim cost does not translate to meaningful quality benefit. Single20 as next research baseline, preserve historical best and app defaults. [CSV](../../benchmarks/wide_full_fresh_30s_summary.csv).

Single20 DeepCubeA496 mean pre-incumbent expansions1913.1835 vs total18361910.0262 (0.01042%); post phase dominates expansion count. New opt-in --post-weight 1..4 overrides only actual weighted OPEN priority after first solution; existing adaptive policy and restart handling continue, but fixed value takes precedence in the forward workspace. Initial search, g/h lower bound, pruning, parent paths, capacity and reclaim unchanged. Restrict to plain packed single-pass portfolio without other ranking experiments. New packed adaptive incumbent trace (first_length, first_seconds, best_seconds, solution_updates; root goal 0; sentinel -1 for other uninstrumented searches) records each strict improvement at advance return before lower/proof exit. Timings include startup and are measured from solve start, not PDB load, and are observation times not exact instruction timestamps. Local standalone GCC C++20 -O3 -Wall -Wextra -Werror test PASS600000 weight selections, strict trace updates3, rejected4, root trace and argument checks. Not full solver verification. [240-search paired pilot](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-post-weight-30s.yml) Single20 adaptive vs fixed1.0 (A* order) and1.2 after first incumbent, Korf50/Stress30, 30s, 32M, same branch stats. Trace checker requires coverage and valid monotonic time/length/update relations and reports mean/p95 first and best solution latency. Actual build and evaluation pending. No default change.

한글 요약: 메모리 확대 보류, Single20 기준 최초 해 이후 순서 최적화로 전환. trace 및 실제 fixed weight 비교는 CI 대기.

## Low fixed post-incumbent weights: completed; higher-weight sweep (2026-12-10)

Run48263911692 artifact16265509029 SHA256 d2ade26f0d6288ac232daf3f0ef68daa9726d9df0c7ccf8724b1171fabcb2bd5 independently verified in local container, ZIP integrity and replay240/240, unique case IDs, paired boards and references, bound/certificate and branch accounting, first/best time and update checks. Korf50 baseline/post1.0/post1.2 exact30/4/27, extra.96/37.96/9.52, worst4/62/54, all certified4, mean first length141.74 and per-case first length/pre-expansions identical (mean2043.06), mean first time.078301/.077062/.076770s, mean best time11.34851/.894148/4.547672s, mean updates18.74/1.08/2.38, post OPEN inserts/exp1.729981/2.119718/1.887885, post bound rejection per nonreverse child20.54296/0/11.89716%, restarts16/46/41. W/T/L0/4/46 and2/33/15. Stress30 mean final length99.9667/134.9667/110.7667, W/T/L0/3/27 and0/21/9, unknown optimum. No >250ms overruns; strict overruns still present. Earlier best time of low-weight modes indicates stagnation at worse solutions, not acceleration at equal quality. Reject both. [CSV](../../benchmarks/post_weight_30s_summary.csv).

Follow-up [320 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-post-weight-sweep-30s.yml) same Single20 32M baseline adaptive vs fixed post weights1.4/1.6/1.8, same Korf50/Stress30 and30s; no new search-policy implementation required. New IncumbentCheckpoints tracks best observed feasible length at fixed elapsed seconds0.1,0.5,1,2,5,10,20,30. Each strict update affects only checkpoints at or after its observed time, earlier values remain unchanged; -1 unsolved at checkpoint, carry solution forward even if search finished early; improvements after30s excluded from 30s checkpoint. Observations at advance return, not exact instruction timestamps. New CSV fields appended; existing incumbent trace unaffected. Local compiled GCC C++20 -O3 -Wall -Wextra -Werror actual standalone checkpoint header/test: 100000 randomized sequences x40 events (4M), 800000 oracle comparisons, boundary/root/invalid tests (3 rejected), wall0.08s RSS1664KiB. Python summary checks monotonic checkpoint lengths, parity, known reference, first/best time agreement (1us tolerance for serialized time) and no future-best leakage, reports coverage and quality among solved inputs. Integration and new benchmark pending CI. Checkpoints are from a 30s run, not independent short-budget results because adaptive policy depends on overall budget. Current Single20 research baseline and app defaults unchanged.

한글 요약: 낮은 고정 weight는 개선/가지치기 정체로 미채택. 더 높은 고정 후보와 시간별 해 품질 곡선 비교 등록.

## Completed higher-weight sweep and warm-start hybrid (2026-12-10)

Run48431023895 artifact16350690543 SHA256 a4f8c1ea2803c7c3d55b7f88ecba5bdaa816fb1c59610e64ff436c5ea2a8c794 independently verified in local container: ZIP integrity, 320/320 path replays, unique cases, matching input/reference, lower/certificate, branch count identities and expansion totals, checkpoint monotonicity/parity/timing, no >250ms overruns. Korf50 baseline/1.4/1.6/1.8 exact30/26/14/9, extra.96/1.2/3/5.4, worst4/6/12/18, best time10.9885/7.0877/8.5491/12.4057s, post enqueued/exp1.737455/1.493829/1.285609/1.190045, bound/noninverse20.1199/31.4523/41.2226/45.5238%, W/T/L vs baseline 3/40/7,1/20/29,0/13/37. Stress30 mean99.9667/100.3/101.3667/103.7, unknown optimum. Lower branching alone not sufficient. Reject all fixed models for final quality. Baseline vs1.4 mean extra at .5/1/2/5/10/20/30s: 15.36/12.2/9.6/6.04/3.52/1.16/.96 vs5.88/3.88/3.04/2.24/1.8/1.44/1.2. At1s 68.20% reduction, at5s62.91%. All50 solved by .1s, so no missing-result bias here. Checkpoints depend on original30s budget; not independent short runs. [Summary](../../benchmarks/post_weight_sweep_30s_summary.csv).

Next opt-in --post-weight 1.4 --post-weight-until SECONDS (positive, below total budget). Fixed priority only while incumbent exists and elapsed time from solve start is before cutoff. Clip current advance interval to cutoff; clock checks and noninterruptible operations may overrun slightly. Keep OPEN, incumbent, lower, reclaim and shadow adaptive controller; after cutoff resume its current weight rather than reset. Existing --post-weight without cutoff still applies throughout the post-incumbent phase; defaults unchanged. Record fixed control interval count and expansions, audit <= post expansions, baseline zero and warm mode exercised. Local GCC C++20 -O3 -Wall -Wextra -Werror standalone exact new header/test PASS1600017 checks including nextafter boundaries and option validation, wall<.01s reported RSS1536KiB. Not integrated solver verification. [320 paired searches](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-post-warmup-30s.yml) Single20 baseline vs warm2/5/10, Korf50/Stress30, same30s, checkpoints and branch counters. Freeze candidates before results; no DeepCubeA496 tuning. Actual effect and build pending CI. Current research baseline unchanged.

한글 요약: 고정 1.4는 초반 해 개선이 빠르나 최종 품질 악화. 2/5/10초 후 적응형 복귀 후보 검증 등록. 분기율 단독 최적화 금지.

## Warm window results and one-way stall-triggered policy (2026-12-10)

Run48447390151 artifact16357024412 SHA256 75151847a9b3076f1349748cd3e053e06141d156d05f925440642c2babee426d. Independent local ZIP and all320 replay, paired board/reference/first length/pre-expansion, bound/certificate, branch totals, fixed expansion accounting and checkpoint timing/parity checks passed. Korf50 baseline/warm2/warm5/warm10 exact31/32/31/32, extra.92/.84/.88/.84, worst4 all, best seconds11.136183/7.579049/7.054289/7.877837, peak RSS1374.879/1369.859/1372.598/1369.801MiB. Warm2 W/T/L3/46/1, warm5 3/45/2, warm10 3/46/1. Stress30 lengths99.9667/99.9/99.9/99.9, all candidates1/29/0, unknown optimum. Warm2 first/best time improvement at best-quality observation, not termination speed; mean total28.670→28.553s. Korf50 1s extra12.32→3.88; 5s5.96→2.36; 10s3.52→1.64; 20s1.16→.96. All50 solved at .5s; at .1s warm2/5 coverage49/48 vs baseline50. Max30.085964s; zero >250ms overruns. Warm2 post branching1.81364 vs1.73871, bound15.92% vs20.14%, restarts31 vs17; quality gain despite larger branching. [CSV](../../benchmarks/warm_window_30s_summary.csv).

Freeze warm2 versus Single20 for full1292 searches on646 inputs, 20 shards max-parallel15, 30s, same memory and branch instrumentation, trace/checkpoint summaries. Candidate not promoted before full evaluation. Separately test one-way stall-based switch: fixed1.4 after first incumbent, stop if elapsed since last strictly improved observed incumbent reaches .25 or .5 seconds, cap5s from solve start. A retired warm phase never reactivates, even after restart/improvement. Clip advance interval to stall deadline, subject to existing noninterruptible operations. Preserve adaptive controller, OPEN, bounds, pruning. Default stall0 preserves existing behavior; positive requires fixed weight and cutoff greater than stall. Local actual standalone GCC C++20 -O3 -Wall -Wextra -Werror PASS2000012 checks, wall0.02s RSS1536KiB, randomized sticky switch and boundary/validation tests; full integration pending. 320 paired searches baseline/warm2/stall250/stall500 on Korf50/Stress30. No tuning on public496. No default or recommendation change. [Full workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-warm2-full-30s.yml), [stall workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-warm-stall-30s.yml).

## Warm2 전체 및 정체 전환 결과, 독립 5초 요인 실험 (2026-12-10)

[전체 평가](https://github.com/Neogr1/24-Puzzle/actions/runs/48475357825) artifact 16370188650, [정체 전환](https://github.com/Neogr1/24-Puzzle/actions/runs/48475357719) artifact 16369178051. 동일 커밋 91f99e0bef175a6c02c7972a8cddb82cb0d332a7aa11a94c507d7d3c17f1f88a. 로컬 ZIP 무결성/SHA256, 전체 1612개 경로 재생, case 중복/입력·참조 일치, 분기·확장 카운터 검증 통과. CI 집계/trace/checkpoint 및 빌드/UI 성공. 로컬 솔버 자체 재실행은 하지 않음. [CSV](../../benchmarks/warm2_full_stall_30s_summary.csv), SHA256 및 상세 조건은 [영문 기록](search.en.md).

DeepCubeA496 baseline/Warm2: 최적 일치438/440, 평균 초과 .245968/.237903, 최대6/4, 최종 반환 해 발견5.8007/3.6480초, 전체22.648/22.355초, RSS1375.297/1378.973MiB, W/T/L3/490/3. Korf50 일치31/30, 초과.84/.92, 최대4/4, W/T/L1/46/3. Own uniform100 평균 길이102.74/102.62, W/T/L4/96/0(최적거리 미상). 전체8/632/6. DeepCubeA496 1/5/10초 체크포인트 초과6.5242/2.0363/.8831 -> 2.2258/.9758/.4919(독립 단시간 실행 아님). 전체 legal/exp3.2461/3.2328, nonreverse/exp2.2461/2.2328, enqueued/exp1.5542/1.6021. 250ms 초과 오버런 없음. 정체 전환 Korf50 네 후보 모두 일치30, 초과.96, 최대4. Warm2/stall250/stall500 W/T/L2/46/2,1/48/1,2/46/2; 최종해 발견10.4614/6.2804/7.0860/6.6416초(baseline 포함). Stress30 길이99.9667/99.9/99.9/99.9, 각1/29/0, 최적거리 미상. Korf 품질 저하와 제한된 최종 이득으로 30초 기본/추천 승격 보류, 단시간 Warm2 우선, stall 보류.

[후속 run 48573125335](https://github.com/Neogr1/24-Puzzle/actions/runs/48573125335), commit 74b262b04f54c59115e839721750fcff5982637aaabbe8e6f8436942b41ee35b. 독립 5초 제한, 적응형/Warm2/고정1.4 × 레코드 8M/32M, Korf50 및 own_uniform100, 900회, 10샤드, 동일 6666 및 계측, 단일 CPU 고정, 실행 순서 교대. DeepCubeA496 튜닝 금지. paired 길이, 정확 일치, 평균/최악 초과, 시간, RSS, 분기 및 재생 검증 후 후보 선정. Own uniform은 관측 상한 비교만 수행. 기본값/연구 추천 유지.

### 시간 및 난이도별 paired 평가 추가

로컬에서 full/stall ZIP 재감사: 전체 1612개 경로 재생, paired 입력/참조, 분기/확장 항등식 통과. [score_paired_time.py](../../tools/score_paired_time.py) 추가, 다섯 suite 디렉터리 및 미해결/해결 혼합·부호검정 합성 테스트 통과. 입력 중복/누락·참조 불일치 검출, 미해결도 승무패/일치율 분모 포함, 예산 이후 체크포인트 제외, 평균 길이 차는 양쪽 모두 해결된 사례만 계산. 최적거리 미상은 빈 값. 기존 경로/체크포인트 검증과 병행. DeepCubeA496 .1/.5/1/2/5/10/20/30초 일치 수 baseline 4/72/128/182/275/354/425/438, warm2 24/149/209/247/328/398/433/440. .1초 해결488/493, .5초 이후 모두 해결. 5초 W/T/L126/365/5, 평균 차 -1.06048수, 최악 +2, 부호검정 p=2.275e-31; 반환 시 3/490/3, 평균 -.00806, p=1.0. 고정 corpus의 보정 전 기술적 비교이며 독립 5초 실험이나 모집단 일반화 증거 아님. 최적거리 <=80,81-90,91-100,101+ 구간 n68/191/203/34, 반환 시 일치68/187/167/16 vs68/187/168/17, 5초 시점62/137/74/2 vs63/155/102/8. 5초 평균 차 -.0294/-.5550/-1.6158/-2.6471수. 어려운 입력 개선 우선, 실제 솔버에서 정답 최적거리를 특징으로 사용하지 않음. 공개 평가 데이터 추가 튜닝 금지, 독립 5초 요인 실험 후 정책 선택.

### 독립 5초 요인 실험 완료 (2026-12-11 KST)

[Run 48573125335](https://github.com/Neogr1/24-Puzzle/actions/runs/48573125335), artifact 16419333855, SHA256 14f762eec7c521aa656fc3fc17d37151c129b079d2b9d98291a3e47d540cdc4b. 비교10/10 및 집계 성공. 로컬 ZIP CRC/digest, 900개 합법 경로 재생, paired 입력/참조/coverage, 하한·certificate, 분기 항등식/확장 합계, checkpoint 단조성·parity, first/best/return 시간 순서 통과. CI 집계/trace/checkpoint 통과. 로컬 솔버 재실행 아님. [CSV](../../benchmarks/weight_memory_5s_summary.csv).

Korf50 baseline8/warm28/fixed8/baseline32/warm232/fixed32 exact14/15/13/14/18/13, 평균 초과2.32/2.08/2.24/2.28/1.88/2.24, 최악8/6/6/8/6/6. OwnUniform100 길이104.24/103.58/103.74/104.10/103.44/103.66(정답 미상). Warm232 vs baseline32 W/T/L7/43/0 및24/76/0, 부호검정 p=.015625 및1.19209e-7(선택 데이터의 보정 전 기술적 결과). Warm232 vs warm28 4/46/0 및8/91/1. Warm28 restart27+54→Warm232 0, 전체 reclaim0, warm232 최대 실제 노드11,126,323. Korf 확장률909673→888732/s, 큐삽입/exp1.6925→1.8331, bound prune24.0752→16.7601%; own 915594→889788/s, 1.7179→1.8613,22.8949→15.2909%. Warm232 최종해 발견1.89793/2.01394초 vs baseline3.03126/3.07868초(종료 시간 아님), 전체 RSS 최대822.488MiB. 900/900 해결, 250ms 초과 오버런0, 전체 최대43.996ms. 최종 목표 미충족.

[후속 run 48675613849](https://github.com/Neogr1/24-Puzzle/actions/runs/48675613849), commit 30c3343453a635c90190c046961d93dd22b1d1f008ec87311dcee535115c5b48. Warm2 32M vs baseline32 동결, 공개 DeepCubeA496 독립 5초 992회, 10샤드, 순서 교대, 단일 CPU, 기존 검증 및 paired-time/난이도 집계. 공개496은 이미 30초 평가에 쓰였으므로 완전 미사용 holdout 아님. 이번 결과로 추가 튜닝하지 않고 새 seed 및 독립 정답 검증을 일반화 평가에 사용. 기본값/30초 추천 유지.

### 독립 5초 공개496 검증 완료 (2026-12-11 KST)

[Run 48675613849](https://github.com/Neogr1/24-Puzzle/actions/runs/48675613849), artifact 16470082893 SHA256 72966dfe786f098837209ce7d50a4813607a1a7f6990cd747281f14c6c13f5ec, 08:58 종료. 로컬 SHA/ZIP 및 992개 경로 replay, coverage, paired 입력·라벨, 하한·certificate·분기 항등식 통과. [CSV](../../benchmarks/warm2_full_5s_summary.csv). Baseline/Warm2 exact336/360(67.74/72.58%), 평균 초과.879032/.673387, 평균 상대오차.923340/.704371%, worst8/8, 평균4.560136/4.527656s, certified73/78, RSS810.090/829.648MiB, W/T/L48/444/4, 평균 차-.205645수, 부호검정 p=1.30653e-10(기술적 결과). 모두 해결, +250ms 초과0, 최대 오버런.040961/.057656s. 5초 최적거리 구간 <=80/81~90/91~100/101+ 일치64/157/107/8→65/167/118/10, n68/191/203/34. Warm2 32M을 5초 연구 기준으로 선정; 기존 앱 기본값 및 30초 추천 유지. 공개496 개별 튜닝 금지, 미사용 holdout 아님.

### Incumbent corridor 및 다중 PDB 실험

현재 해 경로의 모든 상태에서 반경 r 이내 상태를 multi-source BFS로 생성하고, 해당 유도 그래프에서 시작→목표 최단경로 탐색. 개별 window 개선과 달리 경로 여러 지점 간 교차 연결 허용. 더 짧은 유효 경로만 채택, timeout 시 원래 해 유지. [소스](../../tests/corridor_pilot.cpp), [CSV](../../benchmarks/corridor_pilot_summary.csv). 로컬 GCC C++20 -O3 -Wall -Wextra -Werror 합성 테스트 PASS. 기존 5초 Warm232 Korf50/OwnUniform100 150개 해, r4/6/8, cap150000, 추가100ms. 총450회 모두 완전 corridor 생성, timeout0, 개선0. 최대138661노드, 호출 최대69.536ms, 실행 wall .13/.81/6.45s, RSS 최대14708KiB. 기존 5초에 추가 연산한 오프라인 pilot, 동일 예산의 솔버 비교 아님. 추가 예산에서도 이득 없어 해당 후보 보류. 공개496 튜닝 및 솔버 통합 없음.

[Run 48678500763](https://github.com/Neogr1/24-Puzzle/actions/runs/48678500763), commit 386e083395824b6b9d2887dbe2853e19faf0a2c56d41986050e2a38435aca8ed. Warm2 32M 기반 component/direct/multi/dynamic 4종, 기존6666+6666b zero-aware artifact 재사용. Direct 단일은 조회 방식 차이 분리, multi는 고정 분할 및 대칭의 max, dynamic은 두 분할의 비중첩 잔차 cover 최대화. 기존 옵션을 최신 packed Warm2 동일5초와 결합한 신규 비교이며 새 PDB 알고리즘 구현은 아님. Korf50/OwnUniform100 600회, 10샤드, 단일 CPU, 순서 교대, 기존 검증과 paired-time 집계. 최초 shard 패키지 업데이트(Microsoft 저장소 HTTP403) 실패, 나머지 진행 중; 실행 중 실패 job 재시도 요청 GitHub 거절. 중복 실행 금지, 전체 완료 후 실패분 재시도 검토. 큰 개선 우선: 강한 admissible abstraction, 전역 학습 노드 순위(동일 bucket tie-break 한정 탈피), 유효 하한 유지한 양방향 공유 frontier. 
