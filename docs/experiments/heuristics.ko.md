# 휴리스틱 및 PDB 실험

[문서 목차](../README.md) | [English](heuristics.en.md)

## 방향별 거리 휴리스틱 연구

Takahashi의 [Inversion Distance / Walking Distance](https://michael.kim/blog/puzzle/)를 5×5로 일반화합니다. 가로 이동은 행 우선 inversion 수를 바꾸지 않고 세로 이동은 최대 4개를 바꿉니다. 열 방향은 위치와 타일 번호를 모두 전치하여 동일 계산을 수행합니다. 방향별 ceil(I/4)를 해당 방향 이동 횟수의 홀짝성에 맞춰 올립니다. MD/PDB와 단순 합산하면 중복 계산되므로 같은 방향 하한은 max, 서로 다른 방향 하한은 합산합니다.

Quality-v2 원본 646개 보드에서 방향별 Inversion + LC는 LC보다 2/646개에서만 개선되며 최대 증가량은 2회입니다. 따라서 Inversion은 진단용으로 유지합니다. [CSV](../../benchmarks/inversion_audit.csv). 더 강한 후보인 WalkingTable은 목표 행별 타일 개수와 빈칸 행의 추상 상태 전체를 BFS로 계산합니다. 전치된 보드에 같은 테이블을 사용하여 수평 이동 하한도 얻습니다. 65,650,495개 상태를 조합 순위 인덱스로 밀집 저장합니다(거리 배열 약 62.61MiB, 인덱스 별도). `walking-generate`, `walking-validate`, `distance-audit --walking` 실험 명령을 추가하며 일반 솔버의 추천 설정은 변경하지 않습니다. 4×4 회귀 검증은 24,964개 상태 및 최대 방향 거리 35입니다. [검증 및 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-directional.yml).


## 7타일 기본 PDB 구축 성공

[실험 #47668838239](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239), 그룹 `0_1_2_5_6_7_10`: 기본 거리 2,422,728,000개, 추상 상태 확장 4,066,649,868개, 최대 Frontier 459,073,045개(데이터 2,295,365,225바이트), raw 저장 포함 구축 2569.03초, gzip 압축 해제 SHA-256 일치. [Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47668838239/artifacts/15997104604) 전체 크기 659,419,042바이트(메타데이터 포함). 단일 그룹의 결과이며 전체 분할 및 솔버 실행 시간·메모리는 아직 미측정입니다.

[7665 감사 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-seven.yml)는 기존 파일을 재사용하고 raw digest를 확인한 뒤 나머지 기본 그룹을 생성합니다. 기존 6666 Zero-Aware, 기본 7665 및 두 모델의 max 결합의 하한/전체·증분 평가 비용을 측정합니다. `--base-pdb 7665`는 아직 존재하지 않는 7타일 Zero-Aware 파일을 요구하지 않고 결합을 가능하게 합니다. 전체 탐색 실험 전 구체 BFS/증분 검증을 수행하고 환경/RSS를 기록합니다. 기본 모델은 변경하지 않습니다.

## Compact PDB 생성 및 7타일 실험

`--compact-generate`는 순열별 32bit 빈칸 방문 마스크 대신 연결요소별 1바이트 방문 플래그를 사용합니다. 타일 점유 위치 조합별 연결요소를 미리 계산하며 bitmap/popcount 인덱스로 조회합니다. Frontier는 순열 및 연결요소 번호를 5바이트에 저장하고 deque에서 소비합니다. 7타일 점유 조합 480,700개 전체에서 빈 공간 연결요소는 최대 6개입니다. 거리+방문 배열은 기존 표현을 7타일로 확장할 경우 12,113,640,000바이트가 필요한 데 비해 4,845,456,000바이트로 줄어듭니다(Frontier/인덱스 제외).

실험용 7665 분할은 기본 PDB만 지원합니다. 기존 Zero-Aware 파일 형식은 7타일 순위 전체를 표현하지 못합니다. 런타임 잔차 저장은 3/4bit를 지원하며 범위를 초과하면 raw로 유지합니다. [생성 실험](https://github.com/Neogr1/24-Puzzle/actions/workflows/generate-compact.yml)은 6타일 기본/Zero-Aware 전체 출력 일치 및 RSS·시간을 검증한 뒤 가용 메모리·디스크와 Frontier 한도를 확인하여 7타일 그룹 하나의 구축을 시도합니다. 전체 7타일 솔버의 성능은 아직 측정되지 않았습니다.

## 동적 비중첩 PDB 분할 (실험)

기존 6666 및 전치 대칭으로 얻는 8개 6타일 패턴에서 최대 비중첩 조합 10개(완전 분할 2개, 3패턴 조합 8개)를 구성합니다. `--dynamic-partitions`는 각 조합의 PDB 합과 미포함 타일의 Manhattan Distance를 더한 값 중 최대를 사용합니다. 전체 Manhattan Distance에 서로 겹치지 않는 패턴 잔차 합의 최대를 더하는 것과 같습니다. 한 이동의 비용을 중복 계산하지 않으므로 허용적이며 정확한 Zero-Aware 패턴에서는 일관성도 유지합니다. 추가 PDB 파일은 필요 없습니다. 증분 평가에서는 이동 영향을 받는 패턴만 갱신하고 조합 최댓값을 계산합니다. 기존 고정 분할의 Lazy Skip은 이 모드에서 사용하지 않습니다. 전치 대칭이 있는 6타일 Zero-Aware 분할 1~2개를 지원합니다.

[비교 실험](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-dynamic.yml)은 기존 모델, 동적 분할, 동적 분할 + Fingerprint를 Korf50/Stress30에서 동일 10초·500만 레코드로 비교합니다. Korf50 및 OwnUniform100의 초기 휴리스틱 개선량을 별도로 측정하며, 전체/증분 평가 일치, 기존 하한 지배 및 깊이 14 BFS 검증을 수행합니다.


## Linear Conflict 최적화 결과 (Korf50)

[실험 #47658362741](https://github.com/Neogr1/24-Puzzle/actions/runs/47658362741), 200개 경로 검증, 10초 / 500만 레코드.

| 구성 | 평균 오차 | P95 | 최적해 일치 | 평균 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 2.92% | 7.55% | 10/50 | 9.945초 | 4,958,015 |
| Fast Lines | 2.56% | 6.67% | 13/50 | 9.934초 | 5,330,335 |
| Fast State + Bucket | 2.38% | 6.25% | 15/50 | 9.885초 | 6,215,002 |
| 전체 결합 | **2.03%** | **5.71%** | **16/50** | **9.876초** | **6,989,385** |

모든 구성에서 50/50 해결. 전체 결합은 평균 확장 노드 41.0% 증가. 증분 휴리스틱 100만 회는 0.195536초 → 0.149954초로 단축되며 체크섬 81831694가 일치합니다. 깊이 14 검증(218,893개 상태, 728,278개 방향성 이동) 통과. [CSV](../../benchmarks/fast_lines_summary.csv).

## 6타일 Ranking 실험 결과 (Korf50 및 Stress30)

[실험 #47663485038](https://github.com/Neogr1/24-Puzzle/actions/runs/47663485038), 240회 전체 해결 및 경로 검증, 10초 / 500만 레코드.

| Ranking | Korf50 평균 오차 | P95 | 최적해 일치 | 평균 탐색 시간 | Stress30 평균 해 길이 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 기존 | 2.111% | **4.35%** | 14/50 | 9.882초 | **100.77** |
| 고정 6타일 | **2.031%** | **4.35%** | **16/50** | 9.880초 | 100.83 |
| 3+3 분할 | 2.112% | 5.94% | 15/50 | 9.881초 | **100.77** |

기존 및 고정 Ranking이 이번 실험에서 P95 5% 목표를 충족했습니다. 반올림 전 평균 오차는 2%를 초과합니다. Stress30 최적해는 미확인입니다. 이전 최고 평균 기록 2.029% 구성을 추천 상태로 유지합니다.

| 연산 실험 | 기존 | 고정 6타일 | 3+3 분할 |
| --- | ---: | ---: | ---: |
| Ranking 200만 회, 3회 중앙값 | 10.823ms | 9.963ms | 6.001ms |
| 증분 휴리스틱 100만 회 | 135.571ms | 137.360ms | 139.594ms |

유효 순열 127,512,000개 전체가 기존 인덱스와 일치하고 휴리스틱 체크섬(81831694) 및 깊이 14 검증(218,893개 상태, 728,278개 이동)을 통과했습니다. 분할 Ranking의 순수 연산 이점은 증분 휴리스틱에 이어지지 않았습니다. 재측정 및 결합 실험 전에는 선택 옵션으로 유지합니다.

[Ranking 집계](../../benchmarks/rank_summary.csv) · [Stress 집계](../../benchmarks/rank_stress_summary.csv) · [CI 순수 연산](../../benchmarks/rank_ci_micro.csv) · [휴리스틱 측정](../../benchmarks/rank_heuristic.csv).

## 6타일 순열 Ranking 최적화 (실험)

`--rank-fixed`는 6타일 순열의 기존 사전식 순위를 고정 연산으로 계산합니다. `--rank-split`은 3+3 분할에 384KiB 조회 테이블을 적용하고 POPCNT 호출 수를 줄입니다. 기존 PDB 인덱스와 압축 형식은 그대로 유지하며 다른 크기의 패턴은 기존 Ranking을 사용합니다.

로컬 독립 C++ 실험(GCC -O3, 유효 순열 200만 개, 3회 중앙값): 기존 29.116ms, 고정 연산 24.196ms, 3+3 분할 22.274ms. 체크섬 127509969505357 일치 및 모든 입력 비교 통과. 순수 Ranking 측정으로 전체 솔버 시간과는 다릅니다. [CSV](../../benchmarks/rank_micro.csv). [전체 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-rank.yml)에서 순열 127,512,000개 전체 검증 및 Korf50 / Stress30 세 구성 비교를 수행합니다.

## Linear Conflict 조회 테이블 (구현)

`--fast-lines`는 반복적인 행·열 LIS 계산을 7,776바이트 조회 테이블 및 6진수 기반 증분 인덱스로 대체합니다. 휴리스틱 값은 변경하지 않습니다. [Korf50 비교 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-lines.yml)에서 동일한 탐색 예산으로 네 가지 구성을 비교하고 정확한 거리값 일치를 검증합니다.

## Zero-Aware PDB 및 추가 분할

빈칸 접근 가능 연결요소별 정확한 거리가 기존 PDB 최솟값보다 큰 경우에만 희소 레코드를 저장합니다. 거리값 손실이 없습니다. 독립적인 빈칸 명시형 0-1 BFS와 비교한 로컬 검증에서 3타일 303,600개, 4타일 6,375,600개 추상 상태의 거리값이 모두 일치했습니다. 각각 1,448개와 67,651개 상태에서 기존 PDB보다 강한 하한을 제공합니다. 3타일 검증은 CTest에 포함됩니다.

새로운 6타일 분할 `6666b`와 기존 분할의 합산 휴리스틱 및 대각선 대칭값 중 최댓값을 취합니다. `--zero-aware` 사용 시 각 그룹의 `.bin.zero.gz` 파일이 필요합니다. 300만 레코드에서 기존, Zero-Aware, 다중 분할, 두 기법 결합을 비교합니다. [생성 및 벤치마크 Workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-zero-aware.yml).

```sh
./build/puzzle24 generate --pdb 6666 --zero-aware
./build/puzzle24 generate --pdb 6666b --zero-aware
./build/puzzle24 bench --pdb 6666,6666b --zero-aware --packed-pdb --compact --adaptive --nodes 3000000 --seconds 10 --corpus benchmarks/korf50.txt --count 50
```

## Zero-Aware 및 다중 분할 결과 (Korf50)

[실험 #47648344624](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624), 보드 50개, 10초, 300만 레코드, Adaptive / Compact / 3bit PDB. 탐색 200회는 모두 완료되었으며 파일명 중복으로 마지막 요약 작업만 실패했습니다. 성공한 샤드 10개의 원본 Artifact를 직접 집계한 결과입니다.

| 방식 | 실제 평균 오차 | P95 오차 | 최적해 일치 | 평균 탐색 시간 | 평균 확장 노드 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 3.23% | 7.69% | 11/50 | 10.008초 | 6,688,095 |
| Zero-Aware | 3.27% | 7.62% | 9/50 | 10.006초 | 5,514,507 |
| 다중 분할 | 3.40% | 7.69% | 12/50 | 10.009초 | 5,460,649 |
| Zero-Aware + 다중 분할 | **2.98%** | **7.34%** | 11/50 | 9.957초 | 3,907,679 |

모든 구성에서 50개 보드를 해결했습니다. 결합 방식이 가장 좋은 해 품질을 기록했으나 2% / 5% 목표에는 아직 도달하지 않았습니다. 기존 PDB에 추가되는 Zero-Aware 압축 파일은 6666이 269.57MB, 6666b가 272.07MB입니다. 기존 증분 조회 100만 회는 0.129초, Zero-Aware 적용 시 0.278초였습니다. 신규 블록 인덱스는 독립 4타일 추상 상태 6,375,600개 검증을 통과했으며, 6타일 성능은 외부 평가에서 비교합니다.

[집계 CSV](../../benchmarks/zero_aware_summary.csv) · [사례별 해 길이](../../benchmarks/zero_aware_full.csv)

## PDB 저장 용량

| 분할 | 원본 | 무손실 압축 |
| --- | ---: | ---: |
| 444444 | 1.82 MB | 27.84 KB |
| 55554 | 25.81 MB | 533.00 KB |
| 6666 | 510.05 MB | 15.62 MB |

6666은 그룹당 127,512,000개 상태를 저장합니다. 모든 그룹의 최대 MD 차분값은 5입니다. Gzip 압축 결과를 비교하여 3개 그룹에는 3bit Bit Plane, 나머지 1개 그룹에는 Byte 인코딩을 적용했습니다. [그룹별 생성 및 압축 결과](../../benchmarks/6666_compression.csv).

## 증분 휴리스틱 평가

동일 CI에서 합법적인 이동 100만 회를 평가했습니다.

| 분할 | 전체 재계산 | 증분 평가 | 속도 향상 |
| --- | ---: | ---: | ---: |
| 55554 | 0.254초 | 0.112초 | 2.27배 |
| 6666 | 0.296초 | 0.133초 | 2.22배 |

## 타일 그룹 분할 Walking Distance (2026-12-08)

사용자 제안: 수평/수직 각각 12+12 또는 8+8+8 비중첩 타일 집합의 WD 합. 기존 5×5 full WD만 구현되어 있었으며 이번에 별도 실험. 그룹 안 타일은 목표 축 좌표별 개수, 비소속 타일은 익명, 빈칸 축 좌표 포함. 해당 축의 소속 타일 횡단만 cost1, 비소속 타일 횡단 cost0; 직교축은 자유. 0-1 BFS로 정확 추상 거리. 각 full WD 경로를 그룹별 투영하면 비용합이 원래 비용이므로 MD≤sum split WD≤full WD. 각 그룹 거리 합은 실제 타일 이동 비용 분할이므로 허용적·일관적. 그룹별 축 좌표 조합 mixed-radix dense index, invalid 슬롯은 255, settled high bit, 거리<127 검사. 12+12 44,077,950 dense bytes, 8+8+8 1,359,425 bytes, full shared table 65,650,495 bytes; index/queue 별도. Full WD는 두 축 공유 가능, split은 축별 다른 목표 분포 때문에 별도 생성.

직접 C++20 GCC14.2.0 -O3 -Wall -Wextra -Werror, AMD EPYC 9V74 Linux6.18.64 단일 프로세스(affinity 미고정), wall2.61s peak RSS60816KiB exit0. 정확 depth12 42272, 인접 이동141084 모두 통과. uniform10000 parity-corrected seed241208 (최적 미상): MD75.9616 LC78.6688 split12 76.6458 split8 76.0788, MD 강화3288/579, LC 강화780/94. Korf 부분 25개(30초 기준선 완료 shard에서 취득), MD77.16 LC79.8 split12 78.12 split8 77.16, 참조 위반0. [CSV](../../benchmarks/split_wd_pilot.csv), [table counts](../../benchmarks/split_wd_tables.csv). 로컬 /mnt/data/split-wd/pilot.cpp 및 test.log, 실행 종료. 최초 warning 수정 후 Werror 성공. 재현: g++ -std=c++20 -O3 -Wall -Wextra -Werror -Isrc tests/split_wd_pilot.cpp -o /tmp/splitwd && /usr/bin/time -v /tmp/splitwd benchmarks/korf50.txt (전체 Korf50은 신규 CI에서 측정).

새 hybrid 가설: 기존 6666 두 그룹 A,B의 합집합 WD(A∪B)를 구축하고 max(PDB(A)+PDB(B), WD_x(A∪B)+WD_y(A∪B))로 묶음 비용을 강화. 보완 두 그룹에 같은 계산을 더하고 세 가지 pairing 및 transpose 최대. 각 묶음이 비중첩 실제 타일 이동 비용만 세므로 허용적이며 full WD 단순 max보다 강해질 가능성. [실제 PDB 감사 workflow](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-split-wd.yml): full WD 생성 재사용 경로, split 및 pair hybrid 실제 6666 비교, depth12 정확성/인접 일관성 및 Korf50/OwnUniform100, RSS. CI 통합 및 전체 PDB 결합 결과 대기, solver default 변경 없음. 추가 하한 이득이 확인되면 30초 paired search; 그렇지 않으면 보류. 기존 30초 baseline/portfolio/learned rank jobs 유지.

### 실제 6666 결합 감사 완료

[Run 47950138034](https://github.com/Neogr1/24-Puzzle/actions/runs/47950138034), commit 37fa057f, artifact 16118563807 SHA256 757191a77007d5171e787e3188a870c29b30f00947274ac68d88fdce65e73b94 확인. Full WD 65,650,495 상태, 최대 방향 거리70, wall8.46s, RSS91152KiB, index4662360 bytes. 6개 pair WD의 총 dense slots 135493400, 전체 audit wall22.10s/RSS1008280KiB(생성 및 PDB 로딩 포함, 탐색 record 제외), AMD EPYC7763 Ubuntu26.04.1, 1 CPU pinned, 환경 artifact. Depth12 exact42272/edges141084 통과. Korf50 MD75.50 LC78.14 split12 76.18 split8 75.50; full WD77.34, PDB81.50, max(PDB,full WD)81.54, hybrid81.54. OwnUniform100 split12 76.52 split8 76.10 full78.18 PDB81.84 max82.02 hybrid82.04. Full WD 단순 max는 8/150 root 강화, hybrid 9/150, full max 대비 1/150. 12+12 단독은 PDB보다 강한 1/150, 8+8+8 0. [CSV](../../benchmarks/split_wd_pdb_summary.csv). 실제 탐색 비교 미실행, default 보존, pair hybrid 보류.

## 순서 보존 방향별 PDB pilot (2026-12-08)

각 행에 포함된 6개 추적 타일의 상대 순서와 행별 개수, blank 행을 저장. 직교 이동은 같은 행 상대 순서를 바꾸지 않으므로 무료로 제거. 수직 이동에서 추적 타일은 인접 행의 임의 위치 삽입(cost1), 비추적 타일 이동 cost0. 실제 이동은 추상 간선으로 투영 가능, 그룹 내 정확 0-1 BFS 및 비중첩 합, 두 방향/분할 max 및 합으로 허용적. 두 개 6666 분할(기존 및 연속 6개), 전치, 목표 행 개수 동일 테이블 재사용. 8 tables/5904000 bytes/5788800 reached, generation0.259s. GCC C++20 -O3 -Wall -Wextra -Werror, local single process 0.56s/RSS18284KiB, depth12 42272/141084 edges passed. uniform10000 MD75.9616 LC78.6688 ordered77.988 mix78.6702; LC보다 7개 +2, 실제 최적 미상. [CSV](../../benchmarks/ordered_direction_pilot.csv), [source](../../tests/ordered_direction_pilot.cpp). 원본 local /mnt/data/ordered-wd-rd/pilot.cpp에서 미사용 LC 함수 하나 제거한 동일 실험 코드 저장. 기존 6666 PDB 대비 실측 이득 없음(비교 미실행), 작은 이득으로 현 구성 보류, default 유지.

## 비중첩 PDB 및 LC 잔차 결합 (2026-12-08)

각 타일의 실제 이동 횟수 c_t와 MD m_t에 대해 c_t-m_t>=0. 상호 비중첩 PDB 그룹 집합 C는 각 그룹에 대한 잔차 PDB(G)-MD(G)를 합산 가능. C에 포함되지 않은 타일들만 각 행/열 LC의 LIS deficit을 계산하면 해당 타일의 추가 이동만 계산하므로 중복 없음. h=MD+max_C(sum residual(C)+LC_residual(complement C)). 기존 maximal dynamic covers와 달리 nonmaximal/empty cover도 열거, LC 또는 PDB를 포함한 모든 fixed disjoint cover는 admissible; consistency는 exact zero-aware additive patterns 및 restricted LC의 move 비용 분할에서 성립. 8-puzzle 2tile 4+4 대칭 그룹, 47 covers, exact181440/edges483840, LC15.119, 기존 max15.6832, dynamic15.711, fusion15.7913; 개선9764/7286, max+4, 위반0. 실제 로컬 GCC C++20 -O3 -Wall -Wextra -Werror, wall1.02s RSS25876KiB. [CSV](../../benchmarks/line_fusion_8puzzle.csv). [실제 6666 audit](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-line-fusion.yml) depth12/Korf50/OwnUniform100/uniform10000, dynamic vs fused 강도 및 전체 계산 시간/edge consistency. 아직 solver 통합 없음.

### 실제 PDB 감사 및 증분 Fusion (2026-12-08)

Run 47987621497, artifact16135980334 SHA256 d8dbe01aa1a475cdc9f2878e65b3b7ae1bccb725d285cdfc3ed0b5e1663075ca verified locally. 47 covers vs 10 maximal. exact12 42272/141084 edges pass. Korf50 baseline/dynamic/fusion 81.50/81.70/81.86, gains9/4; OwnUniform100 81.84/81.90/82.18 gains17/14; uniform10000 81.9406/82.088/82.3398 gains1943/1233 max+6, full evaluation 0.0211014 vs 0.0513994s (includes reference checks). Audit wall12.77s RSS939504KiB; [CSV](../../benchmarks/line_fusion_pdb_audit.csv).

기존 47개의 disjoint cover를 유지. 32 exclusion masks ×7776 line codes의 248832 byte lookup, nonconflicting line 생략, cover subset sum을 한 번씩 계산, `sum+LC<=best`면 restricted LC 조회 생략. 기존 LineCodes와 8개 그룹 residual 재사용, 이동당 2개 PDB lookup (기존 lazy skip은 사용하지 않아 실제 overhead 가능). Local C++20 GCC -O3 -Wall -Wextra -Werror synthetic100000 (random permutation/goal walks, 실제 PDB 아닌 합성 짝수 residual), 기존 reference 0.813074s vs fast 0.00858182s, checksum3406322 모두 일치, wall0.87s RSS20264KiB. fast 측정은 preencoded lines, 양쪽 모두 PDB lookup 제외, 실제 솔버 speedup 아님. [CSV](../../benchmarks/fast_line_fusion_micro.csv). 커밋 버전은 추가 group validation 포함. [신규 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fast-fusion-30s.yml) Gated8M baseline vs --line-fusion, Korf50/Stress30 160회, shard0 full/after/move/undo vs slow reference 및 1M heuristic benchmark. 통합 검증 및 실제 성능 대기. 기존 capacity 47987621365 유지, 기본값 변경 없음.

### 실제 Fast Fusion 완료 / 최대 조합의 lazy 증분 (2026-12-08)

Run47990367080 artifact16138848062 SHA256 415f6a4881733287608c2dd93f9218602f85b5e49b213cbd17441bb9f1305c25 verified; replay160/160, paired boards/refs/bounds checked. Korf50 baseline/fusion mean extra1.56/1.56, exact23/21, worst6/4, W/T/L4/40/6, mean expanded24237958.66/18444671.94, RSS701.297/722.441MiB. Stress30 mean100.3667/100.1667, W/T/L4/25/1, unknown optima. Full/after/move/undo exact42272/141084 edges and random31998 edges passed. 1M full0.549999/0.726505s, incremental0.150854/0.244859s, checksum82092146/82489524. No general adoption.
[CSV](../../benchmarks/fast_fusion_30s_summary.csv). 고정 cover의 전체 하한 MD+PDB residual+restricted LC는 일관성 및 MD parity 보존. 부모의 비최대 cover는 H-2 이하이고 child에서 최대 +1이므로 H-1을 넘지 못한다. 부모 최대 cover 집합만 저장하여 하나라도 +1이면 정확한 child H+1, 모두 -1이면 H-1. 최대 조합에서 이동 타일이 포함되면 해당 orientation의 group PDB residual delta만 필요한데, 보완 LC는 그대로. 포함되지 않으면 변경 line code의 restricted LC delta만 필요. callback orientation별 한 번만 계산, 즉시 +1에서 중지. 부모 reset/move 시 준비 캐시 무효화. Opt-in --line-fusion --fusion-winners, after 경로만 변경, full 및 move/value 기존 유지. Local GCC C++20 -O3 -Wall -Wextra -Werror synthetic100000 parents/317335 legal edges, MD/PDB parity 및 ±1 제약을 만족하는 합성 그룹 잔차, 평균 최대 cover1.41406/47, group callback299549 vs634670(52.80% 감소), 기존 결합0.0297491s vs lazy0.0278658s (parent 준비 포함, 실제 PDB 제외), checksum10840545, 불일치0, wall0.21s RSS49024KiB. [CSV](../../benchmarks/fusion_winners_micro.csv). [240회 paired](https://github.com/Neogr1/24-Puzzle/actions/workflows/benchmark-fusion-winners-30s.yml) 8M baseline/fast fusion/winners, Korf50/Stress30, 30s, 모두 --branch-stats, 실제 PDB oracle 및 separately timed reset+sibling after 20×uniform10000; 결과/통합 대기. 기존 8/16M full run47991932737 유지. 앱 기본값 unchanged.

### Lazy Fusion 실제 탐색 완료 (2026-12-08)

Run 47997075466, artifact 16141196392 SHA256 86d9199f34e801f96056ac7cef3eac7b5c8d2a5b8dce4f90fa70f73ddec239a4 locally verified. Replay240/240, paired boards/reference/lower and branch accounting. Korf50 baseline/fusion/winners exact23/20/20, mean extra1.52/1.60/1.60, worst6/4/4, W/T/L fusion and winners3/41/6; Stress30 mean100.433/100.167/100.167, W/T/L4/26/0 both, unknown optima. Actual full/after/move/undo exact edges141084 plus random31998 passed, timed reset+all siblings 200000 parents/639960 edges fusion0.569601s vs winners0.473797s (16.82% less), same checksum52747740. Separate 1M heuristic baseline full0.579468s, incremental0.161576s, fusion0.759149/0.264424s; not a winners measurement.
[CSV](../../benchmarks/fusion_winners_30s_summary.csv). 단독 채택 보류. 동일 exact 하한을 더 싸게 계산하므로 16M에서 결합 후보 한 번 비교. 추천16M 및 기본값 유지.

## Tile-detour integer closure (2026-12-09)

Let x_t=(actual tile moves-MD_t)/2. PDB group residual pairs imply sum_{t in G}x_t >= r_G. For each row/column inversion graph, every solution must remove at least one endpoint of each inversion from its goal row/column at some point. Enumerate inclusion-minimal vertex covers of each active line (not only minimum-cardinality covers); a selected tile incurs one forced extra pair on that axis, row and column charged separately. Given a fixed selection of line covers, deduct forced pairs from both regular and transpose group demands; minimize additional pairs on the bipartite group-intersection graph, with one edge per available tile and nonnegative integral edge multiplicity. The incidence matrix of a bipartite graph is totally unimodular; the dual extreme points are independent-set indicator vectors (all vertices incident to an edge, vertex constraints nonnegative), hence the exact residual optimum is the maximum sum of remaining positive demands over disjoint groups. Minimize forced+remaining over the line-cover choices. Any real path satisfies one of these choices, so admissible. This retains all scalar nonoverlapping PDB/LC fusion lower bounds. No claim that the relaxation equals actual optimum. For the exact uncapped value, the consistency intuition is that a move toward goal reduces MD by 1 and does not relax parent constraints when extending a child solution; a move away increases MD by1 and adds at most one extra pair to the moved tile in the parent, covering any parent-only conflict and group residual increment. The exact small-graph edge test below verifies consistency empirically; no capped consistency guarantee.

Local GCC14.2 C++20 -O3 -Wall -Wextra -Werror, independent 0-1 BFS blank-aware four-tile PDBs (two 4+4 partitions, masks {0,1,2,3}/{4,5,6,7} and {0,3,6,1}/{2,4,5,7}) and complete exact 8-puzzle BFS. 181440 states, 483840 directed edges, zero admissibility/consistency violations, mean base/fusion19.7842, closure19.7854, 114 gains over both, max gain2, mean choices1.69896/max24. Evaluation0.174712s, total wall0.33s RSS19156KiB. [CSV](../../benchmarks/detour_closure_exact8.csv). This specific partition pair yielded no ordinary fusion gain and is not the earlier fusion study's partition selection. New audit code limits cover choices to65536 and marks skipped cases (use fusion for reporting only; do not treat fallback as consistent). Local exact test used no cap and never exceeded24 choices; actual capped integration pending CI. [Actual 6666 PDB audit](https://github.com/Neogr1/24-Puzzle/actions/workflows/detour-closure-audit.yml) independent exact12 42272 states/141084 edges, Korf50/OwnUniform100 and frozen uniform10000; report baseline, fusion, closure-or-fusion, gains over fusion, skipped cases, cover choices, combined audit time; no DeepCubeA496 tuning, no search integration. Audit timings include feature extraction and fusion reference, not isolated closure latency. Gain is small in 8-puzzle, wait for 5x5 audit to decide. Existing hard-rank pilot remains active and research recommendation unchanged.

한글 요약: 각 타일 추가 이동 pair에 PDB 두 분할과 row/column conflict 제약을 동시에 부여. 실제 이동 비용 중복 없이 최소화하되 8-puzzle 추가 이득은 매우 작음. 6666 실제 감사 후 채택 여부 판단, 현재 솔버 변경 없음.

## Completed actual detour closure audit (2026-12-09)

Run48095060956 artifact16182158795 SHA256 dd1dd8e4234761fbd863b29003ac5ab95bd588081a2a6f40c906f2f66f3dfa77 verified in local container. [CSV](../../benchmarks/detour_closure_pdb_audit.csv). Exact12 42272 states, closure gain over fusion4; 141084 directed edges passed, skipped0. Korf50 baseline/fusion/closure81.5/81.86/81.9 (one gain over fusion); OwnUniform100 81.84/82.18/82.24 (three gains); uniform10000 81.9406/82.3398/82.3852 (227 gains, all +2), max choices96, skipped0 across all cohorts. Uniform combined audit0.0580053s vs baseline0.0217411s (includes feature extraction and fusion reference; not isolated closure cost). Entire audit18.09s wall RSS630284KiB. Exact8 reproduced 114 gains, 181440 states/483840 edges. Modest incremental benefit; defer search integration, no quality promotion. Capped fallback consistency not established.

한글 요약: 실제 추가 이득이 작아 통합 보류.
