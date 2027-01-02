# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

5×5 슬라이딩 퍼즐을 위한 자체 개발 C++20 Anytime Solver입니다. 시간 및 탐색 레코드 예산 내에서 짧은 해를 찾고 허용적 하한을 계산합니다. 최종 목표는 DeepCubeA의 해 품질과 탐색 효율을 능가하는 것이며 아직 달성하지 못했습니다.

## 빠른 실행

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

[http://localhost:8080](http://localhost:8080)에 접속합니다. **PDB 준비**를 누르면 기존 6666 거리표 4개를 재사용하고 없는 표만 만듭니다. Early 33은 빈칸 보정표 6개를 더 사용합니다. 추천 PDB가 준비되지 않았으면 빠른 시작(준비된 PDB가 없으면 Linear Conflict) 또는 PDB 준비를 사용하세요. 대형 PDB 생성에는 Docker 메모리 8GB 이상을 권장합니다. 데이터 보존을 위해 `docker compose down -v`는 피하세요. 네이티브 실행 및 LAN 접속은 [실행 가이드](docs/guide/usage.ko.md)를 참고하세요.

## 네이티브 빌드

C++20 컴파일러, CMake, zlib 개발 라이브러리가 필요합니다.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

CLI는 0~23을 타일, 24를 빈칸으로 사용합니다. 이동 방향은 빈칸 기준입니다.

```sh
echo '0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23' | ./build/puzzle24 solve --seconds 1
```

## 웹 테스트 모델과 성적 (2026-12-23)

Docker 웹의 기본 모델은 **Early 33 · 5초**입니다. 빈칸을 시작점과 목표 쪽에서 번갈아 움직여 짧은 경로를 찾습니다. 기존 모델은 **모델 변경**에서 선택할 수 있습니다.

| 문제 집합 | 결과 | 기준 |
|---|---:|---|
| 공개 496개 | 매회 496/496 | 알려진 최적 길이와 3회 연속 일치 |
| Korf 50개 | 매회 50/50 | 알려진 최적 길이와 3회 연속 일치 |
| 균일 순열 240개 | 227/240 | 보관된 풀이 중 최단 길이와 일치 |
| 80수 / 300수 섞기 | 120/120 · 119/120 | 보관된 풀이와 섞기 경로 중 최단 길이와 일치 |

공개 집합의 평균 탐색은 4.422초, Korf는 4.825초입니다. 처음 거리표를 준비하고 메모리에 읽는 시간은 제외했습니다. 새 순열에서 99% 이상 일치한다는 목표는 아직 달성하지 못했습니다.

[연구 과정과 실패 분석](docs/research/early33.ko.md) · [웹 업데이트 방법](docs/guide/usage.ko.md) · [33번 검증 자료](research/robust/README.md) · [실험 34](research/trajectory/README.md) · [실험 35와 실패 기록](research/feedback/README.md) · [로드맵](ROADMAP.md)

[실험 36·37과 탐색 구간 공유](research/relay/README.md) · [실험 38·39와 재시도 순서 및 후보 선택](research/consensus/README.md)

## 이전 모델의 비교 기록

아래는 12월 14일까지의 실험입니다. 실행 환경이 달라 각 표 안에서 같은 조건의 결과를 비교하세요.

| 구성 | 코퍼스 / 제한 | 최적 길이 일치 | 평균 초과 | 최대 초과 | 평균 탐색 | 최대 RSS |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 기존 Grouped 5M | Korf50 / 10초 | 16/50 | 1.96 | 6 | 9.864초 | — |
| Warm2 32M | DeepCubeA496 / 5초 | 360/496 (72.58%) | 0.6734 | 8 | 4.528초 | 830 MiB |
| Dense32M + Reclaim20 (30초 연구 추천) | DeepCubeA496 / 30초 | 436/496 (87.90%) | 0.2581 | 6 | 22.667초 | 1375 MiB |
| Warm2 32M (30초 실험 결과) | DeepCubeA496 / 30초 | 440/496 (88.71%) | 0.2379 | 4 | 22.355초 | 1379 MiB |

모든 행에서 전 문제 해결에 성공했습니다. Warm2의 30초 공개 코퍼스 결과는 더 좋지만 Korf50 악화로 30초 연구 추천을 변경하지 않았습니다. 서로 다른 코퍼스나 제한 시간을 직접 paired 비교로 해석하지 않습니다. [웹 카탈로그 결과](benchmarks/grouped_open_summary.csv) · [5초 결과](benchmarks/warm2_full_5s_summary.csv) · [30초 추천](benchmarks/reclaim_full_30s_summary.csv) · [30초 Warm2 실험](benchmarks/warm2_full_stall_30s_summary.csv).

이전 5초 Warm2 기준 모델을 재현하려면 [6666 Zero-Aware PDB](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624)를 준비한 후 실행합니다.

```sh
./build/puzzle24 bench --pdb 6666 --seconds 5 --nodes 32000000 --adaptive --compact --portfolio --packed-pdb --zero-aware --component-zero --lazy-partitions --fast-state --bucket-lower --fast-lines --grouped-open --post-weight 1.4 --post-weight-until 2 --reserve-records --packed-records --packed-index 2 --packed-reclaim-percent 20 --packed-reclaim-single-pass --branch-stats --corpus benchmarks/deepcubea496.txt --count 496
```

PDB 준비 및 웹 제약은 [실행 가이드](docs/guide/usage.ko.md)를 참고합니다. 최종 목표: 최적 길이 ≥99%, 평균 초과 ≤0.02회, 최대 ≤2회, 평균 탐색 ≤5초, 해결률 100%. [평가 프로토콜](benchmarks/PROTOCOL_V2.md). 아직 목표 미달입니다.


### 5초 연구 이력 (2026-12-14)

당시 웹 기본 모델은 Warm2였다. 연구 후보 Mix3 Wide는 기존 Mix3의 초기 Width 512/2048/8192/32768을 유지하고 다섯 번째 pass부터 65536을 사용한다. [동일 실행 비교](https://github.com/Neogr1/24-Puzzle/actions/runs/49134837310)에서 다음 결과를 얻었다.

| 모델 | 코퍼스 | 최적 길이 일치 | 평균 초과 | 최대 초과 | 평균 시간 | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Warm2 | DeepCubeA496 | 349/496 | 0.738 | 8 | 4.538s | 791.238 |
| Mix3 Wide | DeepCubeA496 | 367/496 | 0.573 | 4 | 5.002s | 615.969 |
| Warm2 | Fresh100 | 미확인 | 미확인 | 미확인 | 5.020s | 825.090 |
| Mix3 Wide | Fresh100 | 미확인 | 미확인 | 미확인 | 5.003s | 615.930 |

모두 해결. 공개 코퍼스 W/T/L52/423/21, Fresh100 18/78/4(Wide 기준), Fresh100 평균 길이 Warm2 103.34 / Wide 103.00. Fresh100 최적 길이 미확인. Wide의 평균 시간이 엄격한 5초 목표를 소폭 초과하고 일부 문제 퇴행이 있으므로 웹 모델 채택 전 검증이 필요하다. 이전 Warm2 결과는 별도 실행이며 혼합 비교하지 않는다. [Wide 및 후속 연구](docs/research/vector-persistent-beam.md).
 
## 벤치마크 실행 환경

과거 Quality-v2 고정 기준선: GitHub-hosted Ubuntu Linux x86_64, 4 vCPU 중 솔버는 논리 CPU 하나에 고정, GCC 15.2.0, C++20 Release -O3, GPU 미사용. 20개 샤드에 AMD EPYC/Intel Xeon 6종이 혼재합니다. 정방향 500만 레코드 제한, DeepCubeA496 프로세스 최대 실측 RSS 967.18MiB. 탐색 시간은 PDB 로딩/시작 시간 제외. 정확한 OS 이미지, CPU 클럭, 할당 RAM은 미기록입니다. [상세 실행 환경](docs/experiments/environment.ko.md), [환경 기록 스크립트](tools/capture_benchmark_env.sh), [평가 프로토콜](benchmarks/PROTOCOL_V2.md)을 참고하세요.

## 문서

| 내용 | 위치 |
| --- | --- |
| 설치, PDB 생성, LAN 접속 | [실행 가이드](docs/guide/usage.ko.md) |
| 알고리즘, 옵션, 검증 | [솔버 설명](docs/guide/solver.ko.md) |
| 실행 환경 및 분야별 실험 이력 | [문서 목차](docs/README.md) |
| CSV, 데이터셋, 평가 규격 | [benchmarks/](benchmarks/) |
| 현재 연구 우선순위 | [ROADMAP](ROADMAP.md) |

상세 실험 이력은 분야별 문서에 기록합니다.

[주요 알고리즘 상세 기술 문서](docs/algorithms/README.md): 탐색, 휴리스틱, 적응형 제어의 구현 원리.

PDB는 첫 풀이에서 RAM에 로딩하고 마지막 PDB 풀이 이후 기본 10분 동안 유지합니다. Warm2와 Rank v2 등 동일 PDB 형식의 모델을 바꿔도 재사용합니다. [메모리 유지 설정](docs/guide/usage.ko.md#pdb-메모리-재사용).
