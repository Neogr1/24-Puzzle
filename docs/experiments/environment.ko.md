# 벤치마크 실행 환경

[문서 목차](../README.md) | [English](environment.en.md)

## 벤치마크 실행 환경

Quality-v2 기준선 [실험 #47667435449](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449), 커밋 `268000d6974d28951c4f40fc85788df8c91f532c6b850711e357489cd921781e`:

| 항목 | 기록된 실행 조건 |
| --- | --- |
| 호스트 | GitHub-hosted `ubuntu-latest`, x86_64 VM |
| CPU | 샤드당 4 vCPU (가상 2코어 × 2스레드), 솔버는 taskset으로 논리 CPU 하나에 고정 |
| CPU 종류 (20개 샤드) | AMD EPYC 9V45 (6), 7763 (5), 9V74 (4); Intel Xeon 8573C (2), 8370C (1), 6975P-C (2) |
| 컴파일러 | GCC 15.2.0 (Ubuntu 15.2.0-16ubuntu1), C++20, CMake Release, -O3 |
| GPU | 사용하지 않음 |
| 모델 | 단일 6666 Zero-Aware, Direct Index, 3bit residual, 전치 대칭, Grouped OPEN, Fast State/Lines, Lazy, Compact Portfolio |
| 제한 | 보드당 500만 레코드, 5/10/20초, 샤드·데이터셋별 프로세스 1개와 PDB 로딩 1회 |
| 실측 최대 RSS | DeepCubeA496 / 10초에서 967.18MiB |
| PDB 로딩 및 시작 | 탐색 시간에는 포함하지 않음. DeepCubeA496 프로세스 20개 전체 오버헤드 238.74초(프로세스당 약 11.94초, 독립적인 로딩 실측값 아님) |

CPU 및 컴파일러 [환경 CSV](../../benchmarks/quality_v2_environment.csv), [원본 Artifact](https://github.com/Neogr1/24-Puzzle/actions/runs/47667435449/artifacts/15996456073). 해당 실험의 정확한 OS 이미지 버전, 할당 RAM, 클럭 및 호스트 부하는 미기록이며 물리 CPU 사양으로 추정하지 않습니다. 과거 실험은 서로 다른 호스트에서 실행될 수 있습니다. 새 환경 수집 스크립트 `bash tools/capture_benchmark_env.sh`는 OS·커널, CPU/affinity, 가용 메모리/cgroup 한도, 컴파일러/CMake/빌드 옵션, PDB 파일 크기 및 커밋을 기록합니다. 다른 PC에서 비교할 때는 하드웨어/전원 설정, OS, 컴파일러·최적화 옵션, 사용 스레드, 모델 플래그, 코퍼스·PDB, cold/warm 시작, 탐색 시간과 RSS를 구분해 기록하고 동일한 조건에서 3회 이상 측정하는 것을 권장합니다.
