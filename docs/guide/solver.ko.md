# 솔버 구조 및 검증

[문서 목차](../README.md) | [English](solver.en.md)


[주요 알고리즘 상세 기술 문서](../algorithms/README.md)에서 구현 수식, 의사코드와 파라미터를 확인할 수 있습니다.

## 탐색 알고리즘

- Manhattan Distance 및 LIS 기반 Linear Conflict, Additive PDB, 여러 분할 및 대각선 대칭 휴리스틱의 최댓값을 활용합니다.
- 125bit 보드 인코딩, 해시 기반 중복 상태 검출, 더 낮은 g값 발견 시 노드 재개방을 지원합니다.
- Anytime Weighted A*는 가중치를 4, 2.5, 1.7, 1.3, 1.1, 1 순서로 줄입니다. 기본값은 단계별 재시작입니다. `--reuse`는 OPEN과 best-g를 유지하면서 가중치 큐를 재구성합니다. 레코드 한도에 도달하면 현재 최선의 해와 하한을 유지한 채 다음 가중치에서 재시작합니다.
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

학습된 MLP 모델 파일은 포함되어 있지 않으며 스크립트로 직접 학습해야 합니다. 별도로 동결한 경량 선형 residual 순위 모델 계수는 C++ 연구 코드에 포함되어 있습니다. DeepCubeA 방식의 대규모 가치 신경망과 GPU 배치 추론 기반 탐색은 아직 완성되지 않았습니다.

## 적응형 가중치 제어

`--adaptive`는 가중치 2.2에서 시작합니다. 최초 해를 찾지 못한 상태에서 탐색이 정체되면 가중치를 높입니다. 해를 찾은 뒤에는 현재 해 길이 U, 최적해 하한 L, 경과 시간 비율로 목표 가중치를 계산하고 이전 값과 가중평균하여 부드럽게 변경합니다. 가능한 경우 OPEN과 best-g를 유지하며, 레코드 한도 도달 시 U와 L을 보존하고 다른 가중치에서 재시작합니다. 고정된 6회 탐색이 아니라 시간 제한이나 최적성 증명까지 탐색합니다. 알려진 최적해는 솔버에 전달하지 않습니다.

## 추가 탐색 최적화 옵션

| 옵션 | 기능 |
| --- | --- |
| `--compact` | Open Addressing 기반 best-g 인덱스, 상태 키 중복 저장 제거 |
| `--packed-pdb` | 3bit MD 차분 직접 조회, 표현 범위 초과 그룹은 원본 Byte 방식 사용 |
| `--refine` | 탐색 예산의 최대 15%를 경로 구간 단축에 배정 |
| `--opportunistic-refine` | 새 해가 발견될 때 최대 35ms 동안 경로를 단축하고 전체 탐색 재개 |

Compact 및 경로 개선 옵션에는 `--adaptive`가 필요합니다. 3bit PDB 옵션은 다른 탐색 방식에서도 사용할 수 있습니다. 모두 선택 옵션입니다.

```sh
./build/puzzle24 bench --pdb 6666 --corpus benchmarks/korf50.txt --count 50 --seconds 10 --nodes 3000000 --adaptive --compact --packed-pdb
```

## 정확성 검증 및 비교 실험

```sh
./build/puzzle24 validate --pdb 444444,55554 --steps 14 --count 4
./build/puzzle24 heuristic-bench --pdb 6666 --count 1000000
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --restart
./build/puzzle24 bench --pdb 6666 --steps -1 --count 10 --seed 42 --seconds 10 --nodes 1500000 --reuse
```

독립 BFS 검증기는 휴리스틱의 허용성, 증분 갱신, 표본 입력에 대한 A*, IDA*, 재사용 탐색의 최적 거리를 검증합니다. 6666 CI는 깊이 12까지 42,272개 상태와 141,084개 이동을 검증했습니다. 기존 깊이 14 로컬 검증 범위는 218,893개 상태와 728,278개 이동입니다. 재사용 탐색은 444444와 55554를 함께 사용한 깊이 12 로컬 검증을 통과했습니다.

증분 평가는 변경된 행·열과 PDB 그룹만 갱신합니다. 전체 재계산은 `--full-heuristic`으로 비교할 수 있습니다.

[이전 벤치마크](../../benchmarks/summary.csv) · [개발 로드맵](../../ROADMAP.md)

## 현재 연구용 CLI (2026-12-11)

| 옵션 | 기능 |
| --- | --- |
| `--component-zero` | 정확한 연결요소 Ranking 기반 Zero-Aware 조회, Direct 조회와 상호 배타적 |
| `--reserve-records --packed-records` | 사전 메모리 예약 및 24바이트 레코드 |
| `--packed-index 2` | Dense 정확 키 인덱스 |
| `--packed-reclaim-percent 20 --packed-reclaim-single-pass` | Ranked 메모리 회수 및 단일 패스 재구축 |
| `--post-weight 1.4 --post-weight-until 2` | Warm2: 첫 해 발견 후 탐색 시작 기준 2초까지 고정 가중치, 이후 적응형 |
| `--branch-stats` | 완료된 정방향 확장과 상호 배타적 분기 카운터 |

옵션 간 호환성 제약이 있으므로 [5초 연구 기준 명령](../../README.ko.md#현재-모델-2026-12-11)을 그대로 사용합니다. 웹 API는 검증된 Packed 프리셋을 통해 해당 옵션을 실행합니다. Learned Beam은 순위 결정 전용 실험 후보로 `puzzle24_beam` 및 웹의 실험 프리셋에서 실행할 수 있습니다. [Beam 연구](../research/layer-beam.md), [탐색 실험](../experiments/search.ko.md), [로드맵](../../ROADMAP.md)을 참고합니다.
