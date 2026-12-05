# 24-Puzzle

[English](README.md) | [한국어](README.ko.md)

5×5 슬라이딩 퍼즐을 위한 C++20 Anytime Solver입니다. 제한된 시간과 탐색 노드 수 안에서 가능한 한 짧은 해를 찾고, 별도로 관리하는 허용적(admissible) 휴리스틱을 통해 최적해의 하한을 제공합니다.

## 빌드

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

C++20 컴파일러와 zlib 개발 라이브러리가 필요합니다. Ubuntu에서는 `g++`, `cmake`, `zlib1g-dev`를 설치하면 됩니다. Python 도구에는 NumPy가 필요하며, 선택적으로 신경망을 학습하려면 PyTorch가 필요합니다.

## 실행

보드는 타일 ID 0~24를 각각 한 번씩 포함하며, 24는 빈칸입니다. 목표 상태는 행 우선 순서로 0~24가 배치된 상태입니다. 이동 방향은 빈칸의 이동을 기준으로 합니다.

시간 제한은 PDB 로딩 시간을 제외한 탐색 시간에 적용됩니다. 노드 제한은 RAM 용량이 아니라 유지하는 탐색 레코드 수에 대한 제한입니다.

```sh
echo '0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23' | ./build/puzzle24 solve --seconds 1
./build/puzzle24 bench --count 3 --steps -1 --seed 42 --seconds 10 --nodes 1500000
```

### PDB 생성 및 압축

`--pdb` 옵션을 사용하기 전에 패턴 데이터베이스를 생성합니다.

```sh
./build/puzzle24 generate --pdb 444444
./build/puzzle24 generate --pdb 55554
python -m pip install numpy
python tools/compress.py db/444444/*.bin db/55554/*.bin
./build/puzzle24 verify --pdb 444444
./build/puzzle24 verify --pdb 55554
./build/puzzle24 bench --pdb 55554 --steps -1 --count 3 --seed 42 --seconds 10 --nodes 1500000
```

Gzip 압축 파일만으로도 원본 바이너리 없이 솔버를 실행할 수 있습니다. 생성기는 6666 PDB와 그룹별 생성 옵션인 `--group 0..3`도 지원합니다. 6666은 생성 시 더 많은 메모리가 필요하며 초기 실험에서는 실제 생성 및 벤치마크를 수행하지 않았습니다. [6666 생성 워크플로](https://github.com/Neogr1/24-Puzzle/actions/workflows/generate-6666.yml)는 4개 그룹을 병렬 생성하고 55554와 비교합니다.

## 탐색 알고리즘

- Manhattan Distance 및 LIS 기반 Linear Conflict, Additive PDB, 여러 분할 및 대각선 대칭 휴리스틱의 최댓값을 활용합니다.
- 125bit 보드 인코딩, 해시 기반 중복 상태 검출, 더 낮은 g값 발견 시 노드 재개방을 지원합니다.
- Anytime Weighted A*는 가중치를 4, 2.5, 1.7, 1.3, 1.1, 1 순서로 줄이며 재탐색합니다.
- 가중치가 없는 f값 우선순위 큐를 별도로 유지하여 최적해의 하한을 계산하고, 허용적 휴리스틱을 통해 현재 최선의 해보다 개선될 가능성이 없는 경로를 가지치기합니다.
- `--weight 1`: A*를 실행합니다. `--ida`: 메모리 제한형 IDA*를 실행하며, 가중치를 지정하면 Weighted IDA*로 동작합니다.
- `--weight 2 --first`: 첫 번째 해를 찾는 단일 탐색 패스를 실행합니다.
- `--focal K`: 조건을 만족하는 낮은 f값의 후보 노드 중 최대 K개를 대상으로 선택합니다. `--model PATH`를 지정하면 학습된 점수를 이용해 후보 순서를 정할 수 있습니다. 논문의 K-Focal Search를 완전히 재현한 것이 아니며 GPU 배치 추론도 구현되지 않았습니다.
- 제한 시간이나 노드 수 안에 해를 찾지 못할 수 있습니다. `optimal=1`은 이 구현에서 최적성이 증명되었음을 뜻합니다. 독립 역방향 BFS로 생성한 최적 거리 데이터는 validate 명령으로 검증합니다.
- PDB 생성기는 비용이 0인 빈칸 이동의 연결 영역을 통합하고, 빈칸 위치별 최소 비용을 부분 순열 Ranking으로 저장합니다.
- 압축기는 원본 거리값 및 정확한 MD 차분 `(PDB-MD)/2`에 대해 Byte, 최소 비트 폭 패킹, Bit Plane 등을 적용하고 Gzip 압축 결과가 가장 작은 형식을 선택합니다. 거리값은 손실 없이 복원됩니다. XZ/Zstd 및 1bit Zero-Aware PDB는 아직 구현되지 않았습니다.

## 학습 기반 휴리스틱 (실험적)

```sh
./build/puzzle24 dataset --count 1000 --steps 30 --seconds 1 --nodes 100000 > train.csv
python tools/train.py train.csv model.txt
./build/puzzle24 bench --pdb 55554 --focal 16 --model model.txt --weight 1.2 --count 3 --steps 40
```

학습 데이터는 최적성이 증명된 경로만 사용합니다. 최적 경로의 각 접미 경로 역시 최적입니다.

얕은 CPU MLP는 타일의 목표 위치 대비 변위를 특징으로 사용합니다. 허용적 휴리스틱은 아니므로 탐색 순서를 결정하는 용도로만 사용합니다. 초기 학습 실험에서는 동일 분포의 검증 데이터에서 MAE 3.57회를 기록했습니다. 이는 완전 무작위 보드에서의 검증 결과가 아닙니다.

학습된 모델은 포함되어 있지 않으며 스크립트로 직접 학습해야 합니다. DeepCubeA 방식의 대규모 가치 신경망과 GPU 배치 추론 기반 탐색은 아직 완성되지 않았습니다.

## 로컬 벤치마크

AMD EPYC 9V74 환경에서 단일 스레드로 탐색했습니다. 난수 시드는 42이며 각 설정마다 보드 3개를 사용했습니다. 40회와 80회 입력은 즉시 역방향 이동을 제외한 무작위 이동 횟수로, 알려진 최적해 길이는 아닙니다. `--steps -1`은 균일하게 섞은 풀이 가능한 무작위 보드를 의미합니다. 측정된 탐색 시간에는 데이터베이스 로딩 시간이 포함되지 않습니다.

초기 27개 실험에서 모두 이동 경로 재생으로 검증된 해를 얻었습니다.

### 완전 무작위 보드: 55554 PDB, 10초 제한, 150만 노드 제한

| 사례 | 최적해 하한 | 발견한 해 길이 |
| --- | ---: | ---: |
| 1 | 93 | 123 |
| 2 | 97 | 137 |
| 3 | 94 | 130 |
| 평균 | 94.67 | 130 |

평균 탐색 시간은 7.17초입니다. 세 사례 모두 최적성이 증명되지는 않았습니다. 표본 수가 작으므로 일반적인 성능으로 단정할 수 없으며, 노드 제한으로 인해 개별 탐색 패스가 시간 제한에 도달하기 전에 종료될 수 있습니다. 로컬 측정은 동일 알고리즘의 초기 구현을 기준으로 하며, 업로드 과정에서 일부 코드 정리가 이루어졌습니다. CI에서 다시 빌드 및 벤치마크를 수행합니다.

### PDB 압축 결과

| 분할 | 원본 용량 (바이트) | 압축 용량 (바이트) |
| --- | ---: | ---: |
| 444444 | 1,821,600 | 27,835 |
| 55554 | 25,806,000 | 533,004 |

생성된 11개 압축 파일 모두 Python 및 C++에서 무손실 복원 검증을 통과했습니다. 초기 소스 업로드에는 PDB 파일을 포함하지 않았으며, 로컬 또는 CI에서 생성할 수 있습니다.

벤치마크 원본:
- [전체 요약](benchmarks/summary.csv)
- [완전 무작위 보드 10초 실험](benchmarks/uniform_10s.csv)
- [압축 결과](benchmarks/compression.csv)

## 증분 휴리스틱 평가

타일 이동 시 Manhattan Distance, 영향을 받은 행·열의 Linear Conflict, 각 분할 및 대칭에서 변경된 PDB 그룹만 갱신합니다. A*는 부모 상태의 계산값을 공유하고 IDA*는 하나의 평가기를 갱신 및 복원합니다. 전체 재계산과 비교하려면 `--full-heuristic`을 사용합니다.

```sh
./build/puzzle24 validate --pdb 444444,55554 --steps 14 --count 4
./build/puzzle24 heuristic-bench --pdb 55554 --count 1000000
```

| 항목 | 전체 재계산 | 증분 평가 |
| --- | ---: | ---: |
| 100만 회 휴리스틱 평가 | 0.372초 | 0.134초 |
| IDA* 80회 스크램블 3개 합계 | 0.935초 | 0.486초 |

독립 BFS 검증 범위: 218,893개 상태, 728,278개 이동, 최적 거리 확인용 솔버 입력 55개. 두 IDA* 모드의 해 길이와 확장 노드 수는 동일합니다.

[벤치마크 결과](benchmarks/incremental_search.csv) · [개발 로드맵](ROADMAP.md)
