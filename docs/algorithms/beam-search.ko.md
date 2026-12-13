# Layer Beam Search와 Learned Beam

[알고리즘 목차](README.md) | [공통 휴리스틱](heuristics.ko.md)

## 1. 왜 Beam을 사용하는가

A*는 서로 다른 깊이의 후보들을 전역 OPEN에서 비교하며, 정확한 중복 검출과 최적성 증명에 유리하다. Beam은 깊이별로 제한된 수의 유망한 후보만 유지하여 탐색량과 메모리를 줄인다. 한 레이어에서는 모든 노드의 g가 동일하므로 낮은 h 순서가 낮은 f=g+h 순서와 같다.

이 구현은 고정 폭의 불완전 탐색이다. 폭에서 탈락한 노드는 이후 더 나은 경로가 될 수 있다. 따라서 Beam의 frontier를 모두 소진했다는 사실은 최적성 증명의 근거가 아니다.

## 2. 실제 Layer Beam의 한 패스

```text
nodes = [root record]
frontier = root layer
repeat depth from 0 (최대 180 레이어):
  if deadline: stop
  clear candidates and per-layer hash slots
  for each parent in frontier:
    if g+h >= U: skip parent
    unpack state, initialize incremental evaluator
    for each legal move:
      skip immediate inverse
      build exact 125-bit child key
      skip duplicate key already accepted in this child layer
      compute child h from incremental PDB
      if g+1+h >= U: prune
      if goal: reconstruct path, verify replay, update U
      append candidate with immutable parent ID
    if improved: end pass
  if no candidates: end pass
  if candidates > width:
    nth_element by ordering comparator
    retain exactly width candidates
  append retained candidates to nodes
  frontier = newly appended layer
```

동일 레이어의 후보를 flat open-addressing 해시 테이블에서 정확한 키로 중복 제거한다. 같은 깊이에서는 g가 동일하므로 먼저 채택한 경로를 유지해도 길이 차이가 없다. 단, 한 경로의 직전 이동은 이후 즉시 역이동 배제에 영향을 줄 수 있다. 전체 깊이에 걸친 CLOSED는 유지하지 않는다.

각 노드의 부모 ID는 해당 패스의 nodes 벡터를 가리킨다. 버려진 후보는 부모로 사용되지 않으므로 저장할 필요가 없다. 이전 레이어의 유지 노드는 경로 복원용으로 남긴다. 메모리 복잡도는 대략 O(width × depth) 레코드 + 후보/해시/PDB이다. 부모 수에 따라 실제 후보 수가 변하며, PDB 로딩 메모리는 별도이다.

## 3. Anytime Beam과 폭 스케줄

현재 웹/CLI 구현은 폭 512 → 2048 → 8192 → 32768로 각 패스를 실행하고, 그 이후에는 32768을 반복한다. 각 패스는 새로운 salted hash를 사용하여 동률 경로의 순서를 다르게 만든다. 현재 최선의 해 U는 패스를 넘어 보존한다. 폭이 증가하면 가능한 경로를 더 많이 남길 수 있지만 재탐색 비용이 발생하고, 동률 순서도 달라지므로 이전 패스가 찾은 모든 경로를 다시 방문한다는 보장은 없다.

단순 예: 한 레이어에 후보 2000개, width=512라면 비교 함수 기준 상위 512개를 유지한다. 전체 정렬 대신 nth_element를 사용하므로 선택 후 레이어 내부가 완전히 정렬되어 있을 필요는 없다.

### Pure Beam

비교 순서: (h, salted hash, exact key).
동일 h의 후보에서 특정 경로를 선호할 정보가 없으므로 해시 순서로 다양성을 얻는다. 해시는 재현 가능한 결정적 값이며 난수 기반 최적해 보장은 아니다.

### Rank-Tie Beam

비교 순서: (h, quantized residual, salted hash, exact key).
h가 다르면 PDB가 낮은 후보가 항상 우선이다. 같은 h일 때만 학습 잔차가 작은 후보를 우선한다. 전체 h cutoff는 Pure Beam과 동일하다(같은 후보 집합에서).

### Rank-Global Beam

비교 순서: (256*h+quantized residual, h, salted hash, exact key).
h가 조금 큰 후보라도 예상 잔차가 충분히 작으면 선호할 수 있도록 설계했다. 현재 동결된 모델은 실제 개발 실험에서 기존 h cutoff보다 높은 후보를 유지한 횟수가 0이었다. 따라서 그 실험은 전역 순위가 실제로 다른 h 그룹을 선택하는 효과를 입증하지 않았다.

## 4. 학습 residual의 정확한 정의

학습 목적은 PDB가 설명하지 못한 잔여 이동 수에 대한 순위 추정이다. 모델 출력 r_hat은 비음수이지만 허용적 하한은 아니다.

현재 웹에 포함된 frozen cheap5 선형 모델:

```text
r_hat = max(0,
    -1.616575198916967
    + 0.036147241217365435 * MD
    + 0.078693050947177809 * LC
    + 0.076750249790220673 * h
    - 0.068665388554485396 * misplaced
    - 0.01697679050689832  * blank_dist)
rank = round(256 * r_hat)
```

LC는 MD를 포함한 Linear Conflict 전체 하한이며, h는 PDB와 LC 등을 결합한 기존 하한이다. misplaced는 빈칸을 제외한 목표 위치에 있지 않은 타일 수, blank_dist는 빈칸의 목표 위치까지 MD이다. 부모 MD, LC 계산 결과와 이동 타일의 misplaced delta를 재사용한다. 추가 PDB 조회 없이 특징을 얻는다.

학습 모델이 같거나 큰 h에 대한 상대적 우선순위를 더 잘 구분할 수 있더라도, r_hat을 더한 값을 pruning 또는 인증 L로 사용해서는 안 된다. 실제 솔버에서 U는 replay로 검증된 경로만 갱신하며, Beam의 L은 초기 허용적 하한을 유지한다. U=L인 경우에만 최적 판정한다.

모델 계수: [hard_rank_linear.hpp](../../src/hard_rank_linear.hpp). 학습 데이터/검증 이력: [연구 기록](../research/layer-beam.md). 별도의 12-feature 모델과 MLP/Focal 실험은 현재 웹의 cheap5 Beam과 다른 방식이다.

## 5. 노드 표현

RankedBeamNode는 24바이트:
- Key: 128비트(실제 보드 정보 125비트).
- parent: 32비트.
- meta: 32비트 = h 9 + blank position 5 + move 3 + rank 15.

rank를 1/256 단위로 양자화하면 기존 24바이트 레코드 크기를 유지한다. 반올림 오차는 최대 약 0.001953125이다. root 이동은 sentinel로 인코딩한다. 구현은 필드 범위를 검사한다.

소스: [ranked_beam_node.hpp](../../src/ranked_beam_node.hpp), [layer_beam.hpp](../../src/layer_beam.hpp).

## 6. 실행과 상태

웹은 별도 native executable puzzle24_beam을 호출한다. PDB는 6666 Component Zero + Lazy + Fast Lines이다. Beam의 nodes=0은 자동 폭이라는 API 표기이며 노드가 0개라는 의미가 아니다.

```sh
echo "0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 24 23" | ./build/puzzle24_beam --root db --mode ranktie --seconds 5
```

--mode는 beam, ranktie, rankglobal 중 하나. PDB 준비 필요. CLI는 found, optimal, lower, length, expanded, seconds, peak_nodes 및 경로를 출력한다. PDB 로딩과 탐색 시간은 분리한다. 진행 상황은 stderr telemetry로 전달한다.

### 개발 코퍼스에서 얻은 근거

run48780284119, Korf50/5초:
| 모델 | 최적 길이 일치 | 평균 초과 | 최대 초과 | 확장/s | 최대 RSS |
| --- | ---: | ---: | ---: | ---: | ---: |
| Warm2 | 16/50 | 2.04 | 6 | 855005 | 813.445 MiB |
| Pure Beam | 12/50 | 2.36 | 8 | 1353840 | 615.590 MiB |
| Rank-Tie | 16/50 | 1.88 | 4 | 1330060 | 615.578 MiB |
| Rank-Global | 16/50 | 1.88 | 4 | 1346480 | 615.582 MiB |

이는 동일한 실험의 paired 대조군이다. Rank-Tie는 유망 후보지만 공개496 전체 최고 모델과 동일한 지위를 주장하지 않는다. [결과 CSV](../../benchmarks/beam_learned_selection_5s_summary.csv).

Expanded TT 연구는 이전 레이어에서 확장된 exact key와 최소 g를 epoch별로 저장하여 재방문을 줄였다. 실제 비교에서 처리량 감소 및 품질 개선 없음으로 미채택. Hybrid(1초 Warm2 + Beam)도 초기 해는 개선했지만 전체 5초 Warm2보다 품질이 떨어졌다. 이들은 웹의 현재 Rank-Tie 구성에 포함하지 않는다.

## 7. 한계와 검증

- beam discards를 최적성 증명에 포함하지 않는다.
- 실측 평균 5.001초처럼 clock polling/마무리 비용으로 제한을 조금 넘길 수 있다.
- expanded는 실제 확장 수, legal은 합법적 이동 수, nonreverse는 역이동을 제외한 수, enqueued는 중복 및 하한 가지치기를 통과한 자식 수이다. enqueued/expanded와 실제 보존 폭은 다르다.
- PDB 포함 전체 프로세스 RSS와 레코드 메모리를 혼동하지 않는다.
- 해 품질 비교에서는 known optimum이 없는 OwnUniform100의 평균 길이만 비교하고 exact/오차율은 계산하지 않는다.

## 8. Rank v2 연구 후보

기존 cheap5에 목표 행 불일치, 목표 열 불일치, 행·열 동시 불일치, MD≥3, MD≥5, MD=1인 타일 수를 추가한다. 11-feature 선형 잔차 모델이며 손실은 residual MSE + L2 + 동일 h 형제 노드의 pairwise logistic loss이다. 학습6420 상태/931 pairs, 검증1923/277 pairs로 실제 45개 후보를 적합하고 검증에서 선택했다. 양자화된 순위 정확도66.97→68.05%, MAE2.083→1.965수, 어려운 검증 subset 순위는69.13→67.79%로 하락했다. 검증 데이터에서 선택한 결과이며 독립 test 성능이 아니다. 타일별 misplaced 및 신규 6개 특징의 선형 결합을 25×25 double 상수 테이블로 미리 계산한다. 부모의 타일별 합 S를 구하고 자식은 S+w(tile,to)-w(tile,from)으로 갱신한다. 기존 24B 레코드의 rank15비트 표현과 h 동률 해소 정책을 유지한다. 별도의 PDB 조회는 추가하지 않는다. [연구 코드](https://github.com/Neogr1/24-Puzzle/blob/research/beam-rank-v2/src/beam_rank_v2.hpp), [훈련 및 실험 기록](../research/layer-beam.md). 실제 전체 솔버 성능 검증 전까지 웹 프리셋이나 기존 추천을 변경하지 않는다.

Rank v2 전체 검증(run48792494048)이 완료되어 기존 모델 선택 UI에 저메모리 후보로 추가됩니다. `puzzle24_beam --mode rankv2`로 실행하며 mode3의 동결 가중치와 증분 타일 테이블은 평가 구현과 같습니다. 공개496에서 Warm2/Rank-Tie/Rank v2 평균 초과 0.709677/0.911290/0.721774, 최대 8/6/4수, RSS 808.891/615.703/615.730MiB. Warm2 기본 추천 유지. [전체 비교](../../benchmarks/beam_rank_v2_full_5s_summary.csv).

## Wide 및 Vector/Persistent 연구 (2026-12-14)

Wide는 기존 Mix3의 core/diverse 교대와 순위를 유지하고 pass index4부터 Width65536으로 확대한다. Vector Diversity는 6666 그룹별 거리 벡터의 양자화된 bin을 이용해 같은 h 경계 후보의 일부를 교환한다. Persistent Beam은 탈락 후보의 board와 prefix를 저장하고 다음 pass에서 해당 prefix부터 탐색을 재개하는 제한된 archive 방식이다. 두 변형은 현재 연구 브랜치에서 검증 중이고, 최적성 하한을 변경하지 않는다. [구현과 실험 상세](../research/vector-persistent-beam.md).
