# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

5×5 슬라이딩 퍼즐을 위한 자체 개발 C++20 Anytime Solver입니다. 시간 및 탐색 레코드 예산 내에서 짧은 해를 찾고 허용적 하한을 계산합니다. 최종 목표는 DeepCubeA의 해 품질과 탐색 효율을 능가하는 것이며 아직 달성하지 못했습니다.

## 빠른 실행

```sh
git clone https://github.com/Neogr1/24-Puzzle.git
cd 24-Puzzle
docker compose up --build
```

[http://localhost:8080](http://localhost:8080)에 접속합니다. Docker가 솔버와 작은 PDB를 준비하며, UI에서 실측 추천 모델을 선택하고 누락된 PDB를 생성할 수 있습니다. 추천 PDB가 준비되지 않았으면 빠른 시작을 사용하세요. 대형 PDB 생성에는 Docker 메모리 8GB 이상을 권장합니다. 데이터 보존을 위해 `docker compose down -v`는 피하세요. 네이티브 실행 및 LAN 접속은 [실행 가이드](docs/guide/usage.ko.md)를 참고하세요.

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

## 현재 추천 모델

단일 6666 Zero-Aware PDB, 전치 대칭, Grouped OPEN, Compact Portfolio, Fast State/Lines, 하한 Bucket, Lazy Direct Lookup. [기존 PDB 다운로드](https://github.com/Neogr1/24-Puzzle/actions/runs/47648344624) 또는 [실행 가이드](docs/guide/usage.ko.md)에 따라 생성합니다.

```sh
./build/puzzle24 bench --pdb 6666 --seconds 10 --nodes 5000000 --adaptive --compact --portfolio --packed-pdb --zero-aware --zero-direct --lazy-partitions --fast-state --bucket-lower --fast-lines --grouped-open --corpus benchmarks/korf50.txt --count 50
```

| 실측 코퍼스 | 해결 | 최적 길이 | 평균 오차 / 초과 이동 | 평균 탐색 |
| --- | ---: | ---: | ---: | ---: |
| Korf50 최신 paired 기준선(10초) | 50/50 | 18/50 | 1.8353% (P95 4.3478%) | 9.859초 |
| DeepCubeA496 고정 기준선(10초) | 496/496 | 345/496 | +0.754회 | 8.762초 |

[최신 paired 기준선](benchmarks/root_live_summary.csv) · [고정 기준선](benchmarks/quality_v2_baseline.csv). 동일 추천 모델을 재측정한 값이며 알고리즘 개선은 아닙니다. 서로 다른 실험과 코퍼스이며 동일 하드웨어 직접 비교는 아닙니다. 목표: 최적 길이 ≥99%, 평균 초과 ≤0.02회, 최대 ≤2회, 평균 탐색 ≤5초, 해결률 100%. [평가 프로토콜](benchmarks/PROTOCOL_V2.md).

## 벤치마크 실행 환경

고정 기준선: GitHub-hosted Ubuntu Linux x86_64, 4 vCPU 중 솔버는 논리 CPU 하나에 고정, GCC 15.2.0, C++20 Release -O3, GPU 미사용. 20개 샤드에 AMD EPYC/Intel Xeon 6종이 혼재합니다. 정방향 500만 레코드 제한, DeepCubeA496 프로세스 최대 실측 RSS 967.18MiB. 탐색 시간은 PDB 로딩/시작 시간 제외. 정확한 OS 이미지, CPU 클럭, 할당 RAM은 미기록입니다. [상세 실행 환경](docs/experiments/environment.ko.md), [환경 기록 스크립트](tools/capture_benchmark_env.sh), [평가 프로토콜](benchmarks/PROTOCOL_V2.md)을 참고하세요.

## 문서

| 내용 | 위치 |
| --- | --- |
| 설치, PDB 생성, LAN 접속 | [실행 가이드](docs/guide/usage.ko.md) |
| 알고리즘, 옵션, 검증 | [솔버 설명](docs/guide/solver.ko.md) |
| 실행 환경 및 분야별 실험 이력 | [문서 목차](docs/README.md) |
| CSV, 데이터셋, 평가 규격 | [benchmarks/](benchmarks/) |
| 현재 연구 우선순위 | [ROADMAP](ROADMAP.md) |

상세 실험 이력은 분야별 문서에 기록합니다.
