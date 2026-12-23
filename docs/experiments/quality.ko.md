# 해 품질 기준선 및 참조 데이터

[33번 모델의 성적과 판정 방법](../research/early33.ko.md) · [원자료](../../benchmarks/relative_robust)

[문서 목차](../README.md) | [English](quality.en.md)

## Quality-v2 기준선 및 완료된 실험

[실험 #47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449): 746회 전체 경로 검증.

| 코퍼스 / 제한 | 해결 | 최적 길이 | 최적성 증명 | 평균 길이 | 평균 초과 | 최대 초과 | 평균 탐색 초 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| DeepCubeA496 / 10초 | 496/496 | 345/496 | 84 | 90.165 | 0.754 | 8 | 8.762 |
| OwnUniform100 / 10초 | 100/100 | 미확인 | 5 | 103.620 | 미확인 | 미확인 | 9.713 |
| Korf50 / 5초 | 50/50 | 11/50 | 1 | 104.300 | 3.52 | 16 | 4.973 |
| Korf50 / 10초 | 50/50 | 14/50 | 1 | 102.940 | 2.16 | 8 | 9.873 |
| Korf50 / 20초 | 50/50 | 20/50 | 1 | 102.540 | 1.76 | 6 | 19.674 |

[CSV](../../benchmarks/quality_v2_baseline.csv). 공개 참조 최적 길이 일치율 69.56%, 경쟁 목표 미달. 논문 속도와 동일 하드웨어 비교는 아직 수행하지 않았습니다.

역방향 실험([#47667435530](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435530)): 기준선 1.872%, reverse10 1.951%, reverse20 2.030% 평균 오차. 배정 시간은 상한이며 실제 역방향 평균 시간은 0.045/0.052초입니다. 동적 분할([#47668535344](https://github.com/Neogr1/24-Puzzle/actions/runs/47668535344)): 기준선 2.032%, dynamic 2.077%, dynamic + fingerprint 2.114%; 증분 평가 100만 회 0.150436 → 0.163950초. 초기 하한 평균 증가 Korf50 0.20 / OwnUniform100 0.06회. 두 기법은 선택 옵션 유지. [역방향 CSV](../../benchmarks/reverse_summary.csv) · [동적 분할 CSV](../../benchmarks/dynamic_summary.csv).

Compact 생성([#47668838239](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239)): 6타일 그룹 0 기본 거리 127,512,000개 바이트 일치, Zero-Aware 레코드 21,630,269개 압축 해제 SHA-256 일치. 최대 RSS 1,206,948 → 646,192KiB(-46.5%), 경과 시간 115.91 → 124.64초. 7타일 구축은 별도 실험입니다. [CSV](../../benchmarks/compact_generation.csv)

## Grouped OPEN 결과 및 신규 경쟁 목표

[실험 #47664251454](https://github.com/Neogr1/24-Puzzle/actions/runs/47664251454), 320회 전체 해결 및 경로 검증, 10초.

| 구성 | Korf50 평균 오차 | P95 | 최적 길이 일치 | 평균 탐색 시간 | Stress30 평균 길이 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기존 500만 | 2.10% | 5.94% | 16/50 | 9.876초 | 100.63 |
| Grouped 500만 | **1.91%** | **4.35%** | 16/50 | **9.864초** | 100.63 |
| Grouped 800만 | 2.55% | 7.55% | 16/50 | 9.873초 | 100.90 |
| 기존 800만 | 2.71% | 7.48% | 14/50 | 9.884초 | 101.37 |

Grouped 500만은 기존 평균 2% / P95 5% 마일스톤을 달성했으며 실측 추천 구성으로 반영했습니다. 평균 확장 노드는 7,523,791 → 8,700,127(+15.6%)이며, 800만 확대는 해 품질이 악화되었습니다. [CSV](../../benchmarks/grouped_open_summary.csv)

신규 최종 목표: 공개 참조 코퍼스 기준 자체 솔버 100% 해결, 최적 길이 일치 ≥99%, 평균 초과 이동 ≤0.02회, 최대 초과 ≤2회, 평균 탐색 ≤5초. 중간 경쟁 목표는 ≥97%, ≤0.08회, ≤4회, ≤10초입니다. [벤치마크 프로토콜 v2](../../benchmarks/PROTOCOL_V2.md)는 DeepCubeA 논문 비교, 평가 데이터 역할, 측정 조건을 정의합니다. 현재 모델을 공개 496개 전체, 자체 균일 무작위 100개, Korf50 시간별 품질 곡선에서 측정합니다.

## 외부 최적해 기준 데이터셋

| 데이터셋 | 사례 | 평균 기준 해 길이 | 용도 |
| --- | ---: | ---: | --- |
| Korf50 | 50 | 100.78회 | 개발 및 튜닝 |
| DeepCubeA holdout | 100 | 88.47회 | 외부 평가 |
| DeepCubeA reserve | 396 | 89.65회 | 독립 최종 평가 |
| DeepCubeA 전체 | 496 | 89.41회 | 공개 연구 데이터 재현 |

공개된 496개 해 경로를 모두 재생 검증했습니다. 최적해 길이의 근거는 Agostinelli et al. (2019)의 PDB 기준 결과이며, 이 프로젝트에서 모든 최적성을 다시 증명한 것은 아닙니다. 전체 496개는 두 하위 세트를 포함합니다. 신규 평가 전 고정한 100개를 먼저 비교합니다. [데이터 출처 및 검증](../../benchmarks/CORPORA.md) · [외부 평가 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-deepcubea.yml)

Zero-Aware 조회는 256개 순열 인덱스 단위의 블록 디렉터리를 이용하여 희소 레코드의 이진 탐색 범위를 줄입니다. 디스크 형식 및 휴리스틱 값은 동일합니다.


## DeepCubeA100 결과

[실험 #47649338954](https://github.com/Neogr1/24-Puzzle/actions/runs/47649338954), 동일 보드 100개, 10초, 300만 레코드. 샤드에서 결과를 복구하고 400개 해 경로를 모두 재생 검증했습니다.

| 구성 | 해결률 | 평균 오차 | P95 오차 | 최적해 일치 | 평균 탐색 시간 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 100/100 | 1.58% | 5.88% | 57/100 | 9.325초 |
| 다중 분할 | 100/100 | 1.50% | 6.06% | 58/100 | 9.306초 |
| Zero-Aware | 100/100 | **1.04%** | **4.26%** | 65/100 | **9.115초** |
| Zero-Aware + 다중 분할 | 100/100 | 1.13% | 4.94% | 65/100 | 9.122초 |

DeepCubeA100에서는 Zero-Aware 두 구성이 평균 2%, P95 5% 목표를 달성했습니다. 난도가 높은 Korf50과 아직 사용하지 않은 DeepCubeA396은 별도로 평가합니다. [집계 CSV](../../benchmarks/deepcubea100_summary.csv) · [사례별 해 길이](../../benchmarks/deepcubea100_results.csv).

## Korf50: 10초 해 품질 벤치마크

[GitHub Actions 실험 #47544676580](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580). 표준 보드 50개 전체, 6666 PDB, 150만 탐색 레코드 제한, 단일 스레드. 알려진 최적해 길이는 평가에만 사용합니다.

| 지표 | 고정 가중치 | 적응형 가중치 |
| --- | ---: | ---: |
| 해결률 | 50/50 | 50/50 |
| 최적해와 동일한 길이 | 3/50 | 7/50 |
| 평균 해 길이 | 110.54회 | 104.82회 |
| 실제 평균 오차 | 9.52% | **3.95%** |
| P95 실제 오차 | 23.30% | 9.26% |
| 평균 탐색 시간 | 4.159초 | 10.013초 |
| 평균 확장 노드 | 1,819,467 | 4,816,688 |

평균 실제 오차 5% 이하 목표를 이 데이터셋에서 달성했습니다. [개별 측정값](../../benchmarks/korf50_full.csv) · [전체 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47544676580/artifacts/15943560963)

## 완전 무작위 보드

GitHub Actions [실험 #47541531730](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730). 동일한 풀이 가능 보드 10개, seed 42, 보드별 10초 및 150만 탐색 레코드 제한, 대각선 대칭 적용, 단일 스레드. PDB 로딩 시간은 제외합니다.

| 지표 | 55554 | 6666 |
| --- | ---: | ---: |
| 해결률 | 10/10 | 10/10 |
| 최적성 증명 | 1/10 | 1/10 |
| 평균 해 길이 | 115.4회 | **109.0회** |
| 평균 최적해 하한 | 88.8회 | **91.0회** |
| 평균 상대 오차 상한 | 28.44% | **18.56%** |
| 평균 탐색 시간 | 3.927초 | **3.328초** |
| 평균 확장 노드 수 | 1,997,802 | **1,749,281** |

상대 오차 상한은 각 보드의 (해 길이 / 최적해 하한 − 1)의 평균입니다. 실제 최적해 대비 오차는 이보다 작을 수 있습니다.

| 사례 | 55554 해 길이 | 6666 해 길이 | 55554 하한 | 6666 하한 |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 123 | 121 | 93 | 93 |
| 1 | 137 | 133 | 97 | 99 |
| 2 | 130 | 124 | 94 | 96 |
| 3 | 95 | 93 | 87 | 91 |
| 4 | 68 | 68 | 68 | 68 |
| 5 | 135 | 143 | 99 | 101 |
| 6 | 137 | 117 | 99 | 101 |
| 7 | 79 | 75 | 69 | 73 |
| 8 | 137 | 115 | 97 | 99 |
| 9 | 113 | 101 | 85 | 89 |

[개별 측정값 CSV](../../benchmarks/ci_6666.csv) · [전체 CI Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47541531730/artifacts/15941931275)

## 30초 품질 우선 연구 단계 (2026-12-08)

사용자 요청으로 연구 입력당 탐색 한도를 30초로 완화. 최종 평균 탐색 5초와 해 품질 목표는 유지한다. Phase A: 30초에서 해결률 100%, exact ≥97%, mean extra ≤0.08, worst ≤4의 중간 관문 이후 exact ≥99%, mean extra ≤0.02, worst ≤2 달성. Phase B: 독립 hard cohort와 반복 비교로 검증한 후보를 동결하고 30/20/15/10/7/5초 품질 곡선을 측정해 시간 단축. 단일 CPU, RSS 2GiB 목표 유지. 해 품질 향상과 시간 예산 증가 효과를 구분. 기존 추천 모델 및 실행 기본값 변경 없음.

[30초 기준선 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-quality-30s.yml)는 기존 Direct 6666 5M의 DeepCubeA496, OwnUniform100, Korf50 총 646회 측정. [30초 paired workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-portfolio-30s.yml)는 Direct5M, Gated5M, Gated8M, Epoch8M(2500ms) 4개 후보의 Korf50/Stress30 총 320회 비교. 기존 5/10초 run 47943155081은 그대로 완료시키고 별도 보존. 기존 corpus별 기준선 CSV를 덮어쓰지 않음. 30초 신규 결과 아직 미확정. 자세한 관문 및 보고 방식은 [PROTOCOL_V2](../../benchmarks/PROTOCOL_V2.md).

## 30초 기준선 완료 (2026-12-08)

[Run 47944662325](https://github.com/Neogr1/24-Puzzle/actions/runs/47944662325), commit 5cce8234, artifact 16116904362 SHA256 67a9c6967afa2d3b680701d2c87327b1f0ba23eefd87c329294a4aaa9dc18986 로컬 확인. 독립 Python 646/646 path replay, unique ID/coverage, lower≤length/known reference, optimal certificate flag 검사 성공. 별도 정확 탐색 증명은 아님. 20개 shard, 단일 CPU 고정, 환경/원본 CSV/time/metrics JSON은 artifact. [집계](../../benchmarks/quality_30s_baseline.csv), [난이도별](../../benchmarks/quality_30s_strata.csv). DeepCubeA496 496/496 solved, exact372/496(75%), certified88, mean extra0.6370968, P95 extra4, max10, mean25.2323s, peak RSS969.227MiB. Korf50 exact20/50, mean extra1.76, worst6, mean29.4639s. OwnUniform100 mean length103.72, certified5, unknown optima, mean28.7136s. DeepCubeA496 d>100 exact9/34, certified0, extra2.6471, worst10: hard tail 우선 개선 필요. 과거 10s 기준선과 시간/하드웨어 달라 순수 알고리즘 개선으로 간주하지 않음. 최종 목표와 격차 여전. 기본 solver unchanged. 기존 30s portfolio 및 학습 ranking 진행 중, split WD 실험 병행.

## Gated8M 30초 전체 평가 완료 (2026-12-08)

Run 47958954518, artifact 16124285914 SHA-256 f959125783519e6f6a879833676c75e1df73bc115c67cc3f62a29bd9248952d4 verified. Independent replay 646/646, matched board IDs/reference against Direct 5M artifact16116904362 (also replayed). DeepCubeA496 exact388/496, certified107, mean extra0.5040323, P95 2, worst6, mean24.54735s, RSS722.58594MiB, restarts1846, W/T/L33/457/6. Korf50 exact23/50, extra1.52, worst6, mean29.47459s, RSS722.05859MiB, W/T/L8/39/3. OwnUniform100 mean length103.30, certified5, unknown optima, mean28.73702s, RSS705.57031MiB, W/T/L17/81/2. Separate runners; not controlled latency comparison.
[CSV](../../benchmarks/gated8m_quality_30s.csv). 30초 연구 추천 갱신, 기존 사용자 실행 기본값과 과거 시간 예산 추천은 유지. 동일 조건에서 이전 paired 및 독립 결과와 방향 일치. 30초 목표 품질 미달, 추가 강화 우선.

## Gated8M/16M 전체 paired 및 분기율 (2026-12-08)

[Run 47991932737](https://github.com/Neogr1/24-Puzzle/actions/runs/47991932737), commit 22594904, [artifact 16139696564](https://github.com/Neogr1/24-Puzzle/actions/runs/47991932737/artifacts/16139696564), SHA-256 71c6ac82a21d2704817b058ee638dc8df11d8259b213243ca1dd668ce3976c38. [CSV](../../benchmarks/capacity_full_branch_30s_summary.csv).

독립 Python 1292/1292 path replay, corpus별 동일 ID/board/reference, lower≤reference≤length (known), certificate flag, pre/post legal=inverse+duplicate+bound+fresh+better, expansion 합산 일치 모두 검증. 20개 shard, 단일 CPU, 30초 고정 및 동일 branch profile. DeepCubeA496 8M→16M exact383→410, certified107→144, extra0.520161→0.395161, P95 2→2, worst6→6, mean24.5531→23.4468s, peak RSS722.234→1030.813MiB, W/T/L36/454/6. Korf50 exact22→24, extra1.56→1.40, worst6→4. OwnUniform100 mean length103.24→102.92 (정확 최적해 미상), W/T/L13/84/3. 16M을 30초 연구 추천으로 갱신; 앱 기본값 및 역사적 단시간 추천 유지. 기존 별도 8M 결과는 덮어쓰지 않는다.

DeepCubeA496 합법/생성/OPEN 삽입 분기율 3.25377/2.25377/1.64868→3.24739/2.24739/1.66420. 초기 해 전 삽입 분기율 양쪽2.34276, 초기 해 후1.64861→1.66413. 총 expansion9,936,705,928→9,197,744,266, restart1794→688. 삽입 분기율이 더 낮아야 항상 좋은 것은 아님: 보유 레코드 한도가 달라 탐색 상태 분포/재시작 횟수도 달라진다. 별도 계측 오버헤드 평가 미완료. 정확 최적성은 참조 길이/솔버 인증에 의존. 최종 품질 기준 미달.

## Packed32M full paired promotion (2026-12-08)

[Run48029154659](https://github.com/Neogr1/24-Puzzle/actions/runs/48029154659), artifact16158290269 SHA256 0a0c274b559234e3f7b2b6d810c49615341a4b0467501af95c7ff8e206c9b5c4, independently checked. 1292/1292 path replay, matching board/reference and IDs, lower/reference/length and certificate consistency, branch accounting and expansion equality. DeepCubeA496 16M→packed32M exact411→428 (86.29%), certified145→181, mean extra0.391129→0.306452, worst6→6, time23.498831→22.933226s, RSS1031.246→1432.984MiB, W/T/L24/470/2, restarts666→247, OPEN/exp1.664814→1.586711, bound prune23.4820→26.8041%. Korf50 exact24→28 extra1.48→1.12, W/T/L7/43/0; OwnUniform100 length103.04→102.88 W/T/L14/82/4, unknown optima. [CSV](../../benchmarks/packed32_full_30s_summary.csv). Promote frozen packed32M without new index for 30s research; runtime defaults and historical short-budget recommendations unchanged. Not pure representation comparison; repeated public evaluation, no independent generalization claim. Quality targets not met.

30초 연구 추천 packed32M으로 갱신. 기존16M은 역사적 비교로 보존.

## Dense32M+Reclaim20 full paired promotion (2026-12-08)

Run48058337885 artifact16171175429 SHA256 931da1e7046cebdf54f080b731abb55de3ca07296ccdec68c6f7ca89b56c6efc independently checked. 1938/1938 independent replay, matching case/board/reference, certificate/bound and branch expansion accounting. DeepCubeA496 packed/dense/reclaim exact430/429/436, certified181/185/186, extra0.302419/0.306452/0.258065, worst6 all, seconds22.888599/22.665288/22.667116, peak RSS1435.293/1366.617/1375.387MiB, restarts252/261/107, enqueued/exp1.585454/1.592041/1.547585, W/T/L reclaim10/486/0; 219 successful reclaims and432.374712s total reclaim cost. Korf50 exact28/28/31 extra1.08/1.08/.92; OwnUniform100 mean102.80/102.82/102.72 unknown optima. Reclaim vs packed across646 inputs W/T/L18/628/0. Strict >30s 315/311/310 of496, max30.086487/30.079703/30.098499, >30.25s zero. Promote frozen Dense32M+Reclaim20 for 30s research only, all historical/default configurations retained. Repeated public test comparison not an independent generalization claim. [CSV](../../benchmarks/reclaim_full_30s_summary.csv). Intermediate/final quality gates unmet.

30초 연구 추천 승격, 앱 기본값 변경 없음.

### 5초 연구 이력 (2026-12-14)

당시 웹 기본 모델은 Warm2였다. 연구 후보 Mix3 Wide는 기존 Mix3의 초기 Width 512/2048/8192/32768을 유지하고 다섯 번째 pass부터 65536을 사용한다. [동일 실행 비교](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310)에서 다음 결과를 얻었다.

| 모델 | 코퍼스 | 최적 길이 일치 | 평균 초과 | 최대 초과 | 평균 시간 | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Warm2 | DeepCubeA496 | 349/496 | 0.738 | 8 | 4.538s | 791.238 |
| Mix3 Wide | DeepCubeA496 | 367/496 | 0.573 | 4 | 5.002s | 615.969 |
| Warm2 | Fresh100 | 미확인 | 미확인 | 미확인 | 5.020s | 825.090 |
| Mix3 Wide | Fresh100 | 미확인 | 미확인 | 미확인 | 5.003s | 615.930 |

모두 해결. 공개 코퍼스 W/T/L52/423/21, Fresh100 18/78/4(Wide 기준), Fresh100 평균 길이 Warm2 103.34 / Wide 103.00. Fresh100 최적 길이 미확인. Wide의 평균 시간이 엄격한 5초 목표를 소폭 초과하고 일부 문제 퇴행이 있으므로 웹 모델 채택 전 검증이 필요하다. 이전 Warm2 결과는 별도 실행이며 혼합 비교하지 않는다. [Wide 및 후속 연구](../research/vector-persistent-beam.md).
